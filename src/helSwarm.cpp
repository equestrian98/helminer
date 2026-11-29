// LAN advert protocol v1. Open adverts carry metrics only. Paired adverts are AES-GCM authenticated.
#ifdef HELTEC_WIFI_LORA_32_V4
#include "helSwarm.h"
#include "heltecPrograms.h"
#include "helMinerDevice.h"
#include "helLocal.h"
#include "heltecPools.h"
#include <WiFiUdp.h>
#include <WiFi.h>
#include <Preferences.h>
#include <mbedtls/gcm.h>
#include <atomic>
#include <cmath>
namespace {
constexpr uint16_t port=42473;
enum Role : uint8_t { Off, Discover, Lead, Follow };
struct Group {uint8_t role=Discover;uint8_t leader[6]{}, key[16]{};};
struct Beacon {uint8_t mac[6],tls,role;float rate;uint32_t utc; uint8_t brightness; char pool[81]; HeltecPrograms programs;};
struct Frame {uint8_t magic[4],paired,nonce[12],tag[16],body[sizeof(Beacon)];};
struct Peer {uint8_t mac[6]{};bool tls=false;uint32_t ip=0,seen=0;float rate=0;char pool[81]{};};
portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
Group group;
Peer peers[24]{};
WiFiUDP udp;
uint32_t boundIp,lastSend,lastChange;
std::atomic<bool> reload{true};
String macText(const uint8_t *m){char s[13];snprintf(s,sizeof s,"%02x%02x%02x%02x%02x%02x",m[0],m[1],m[2],m[3],m[4],m[5]);return s;}
bool unpack(const char *s,uint8_t *out,unsigned n){
  for(unsigned i=0;i<n;++i){
    auto digit=[](char c)->int{return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?10+c-'a':-1;};
    int a=digit(*s++),b=digit(*s++);if(a<0||b<0)return false;out[i]=(a<<4)|b;
  }return true;
}
bool crypt(Frame &f,Beacon &b,const Group &g,bool send){
  mbedtls_gcm_context ctx;mbedtls_gcm_init(&ctx);
  int rc=mbedtls_gcm_setkey(&ctx,MBEDTLS_CIPHER_ID_AES,g.key,128);
  if(!rc && send)rc=mbedtls_gcm_crypt_and_tag(&ctx,MBEDTLS_GCM_ENCRYPT,sizeof b,f.nonce,12,f.magic,5,
     (uint8_t*)&b,f.body,16,f.tag);
  else if(!rc)rc=mbedtls_gcm_auth_decrypt(&ctx,sizeof b,f.nonce,12,f.magic,5,f.tag,16,f.body,(uint8_t*)&b);
  mbedtls_gcm_free(&ctx);return rc==0;
}
void receive(const Beacon &b,uint32_t ip,const Group &g,uint32_t now){
  if(!std::isfinite(b.rate)||b.rate<0 || b.rate>100000 || b.tls>1 || b.role>Follow)return;
  int slot=-1;
  portENTER_CRITICAL(&guard);
  for(int i=0;i<24;++i){
    if(peers[i].ip && !memcmp(peers[i].mac,b.mac,6)){slot=i;break;}
    if(slot<0 && (!peers[i].ip || now-peers[i].seen>30000))slot=i;
  }
  if(slot>=0){auto &p=peers[slot];memcpy(p.mac,b.mac,6);p.ip=ip;p.tls=b.tls;p.rate=b.rate;p.seen=now;memcpy(p.pool,b.pool,80);p.pool[80]=0;}
  portEXIT_CRITICAL(&guard);
  if(g.role!=Follow || b.role!=Lead || memcmp(b.mac,g.leader,6) || !validPrograms(b.programs))return;
  const int64_t utc=time(nullptr);
  if(utc<1704067200 || llabs(utc-(int64_t)b.utc)>20 || b.utc<=lastChange)return;
  lastChange=b.utc;
  if(b.brightness>=1 && b.brightness<=100)setSwarmBrightness(b.brightness);
  uint32_t rev;auto local=heltecPrograms(rev);
  if(memcmp(&local,&b.programs,sizeof local) && saveHeltecPrograms(b.programs))
    auditEvent("Info","OLED-Programme vom Swarm übernommen");
}
}
void refreshSwarm(){reload.store(true);}
bool configureSwarm(unsigned role,const char *code){
  Group g;if(role>Follow)return false;g.role=role;
  if(role>=Lead){
    if(strlen(code)!=45 || code[12]!='-' || !unpack(code,g.leader,6) || !unpack(code+13,g.key,16))return false;
    uint8_t mac[6];WiFi.macAddress(mac);
    if((role==Lead)!=(memcmp(g.leader,mac,6)==0))return false;
  }
  Preferences p;if(!p.begin("helminer",false)||p.putBytes("swarm",&g,sizeof g)!=sizeof g)return false;
  reload.store(true);return true;
}
void swarmRun(bool online,float rate,bool secure){
  static uint32_t lastPoll;uint32_t now=millis();
  if(now-lastPoll<200)return;lastPoll=now;
  static bool protectedWeb=false;
  if(reload.exchange(false)){

    Preferences p;Group g;
    if(p.begin("helminer",true) && p.getBytesLength("swarm")==sizeof g)p.getBytes("swarm",&g,sizeof g);
    protectedWeb=localPasswordEnabled();
    portENTER_CRITICAL(&guard);group=g;for(auto &peer:peers)peer=Peer{};portEXIT_CRITICAL(&guard);
    lastChange=0;setSwarmBrightness(0);
  }
  Group g=group;
  if(!online || g.role==Off || (protectedWeb && g.role==Discover)){
    if(boundIp)udp.stop();boundIp=0;return;
  }
  uint32_t ip=WiFi.localIP(),mask=WiFi.subnetMask();
  if(!ip || !mask)return;
  if(boundIp!=ip){udp.stop();if(!udp.begin(port))return;boundIp=ip;}
  uint8_t mac[6];WiFi.macAddress(mac);
  if(now-lastSend>=7000){
    lastSend=now;Beacon b{};memcpy(b.mac,mac,6);b.tls=secure;b.role=g.role;b.rate=rate;b.utc=time(nullptr);
    Frame f{};memcpy(f.magic,"HM10",4);f.paired=g.role>=Lead;
    size_t length=offsetof(Frame,body)+offsetof(Beacon,brightness);
    if(f.paired){
      uint32_t rev;if(g.role==Lead){b.programs=heltecPrograms(rev);b.brightness=oledBrightness();}
      const auto &pools=heltecPools();strlcpy(b.pool,pools.profiles[pools.active].host,sizeof b.pool);
      esp_fill_random(f.nonce,12);if(!crypt(f,b,g,true))return;length=sizeof f;
    }else memcpy(f.body,&b,offsetof(Beacon,brightness));
    if(udp.beginPacket(IPAddress(ip|~mask),port)){udp.write((uint8_t*)&f,length);udp.endPacket();}
  }
  for(unsigned i=0;i<4;++i){
    int n=udp.parsePacket();if(!n)break;
    const uint32_t other=udp.remoteIP();Frame f{};int got=udp.read((uint8_t*)&f,sizeof f);udp.flush();
    if(other==ip || (other&mask)!=(ip&mask) || got!=n || memcmp(f.magic,"HM10",4) || f.paired!=(g.role>=Lead))continue;
    Beacon b{};
    if(f.paired){if(n!=sizeof f||!crypt(f,b,g,false))continue;}
    else{if(n!=offsetof(Frame,body)+offsetof(Beacon,brightness))continue;memcpy(&b,f.body,offsetof(Beacon,brightness));}
    if(memcmp(b.mac,mac,6))receive(b,other,g,now);
  }
}
void swarmStatus(JsonDocument &doc,float localRate){
  Peer snapshot[24];portENTER_CRITICAL(&guard);memcpy(snapshot,peers,sizeof peers);uint8_t role=group.role;portEXIT_CRITICAL(&guard);
  uint8_t mac[6];WiFi.macAddress(mac);doc["id"]=macText(mac);doc["role"]=role;doc["localRate"]=localRate;
  float total=localRate;const uint32_t now=millis();auto nodes=doc.createNestedArray("peers");
  for(const auto &p:snapshot){
    if(!p.ip || now-p.seen>30000)continue;
    auto row=nodes.createNestedObject();row["id"]=macText(p.mac);row["ip"]=IPAddress(p.ip).toString();
    if(p.pool[0])row["pool"]=String(p.pool);row["rate"]=p.rate;row["tls"]=p.tls;row["age"]=(now-p.seen)/1000;total+=p.rate;
  }
  doc["total"]=total;
}
#endif
