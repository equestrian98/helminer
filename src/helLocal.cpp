#ifdef HELTEC_WIFI_LORA_32_V4
#include "helLocal.h"
#include <WiFi.h>
#include <esp_timer.h>
#include <Preferences.h>
#include <mbedtls/pk.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/oid.h>
#include <mbedtls/sha256.h>
#include <mbedtls/base64.h>
#include <mbedtls/pkcs5.h>
#include <memory>

namespace {
int randomBytes(void *,unsigned char *out,size_t n){ esp_fill_random(out,n);return 0; }
struct Key {
  mbedtls_pk_context ctx;
  Key(){mbedtls_pk_init(&ctx);}
  ~Key(){mbedtls_pk_free(&ctx);}
  bool generate(){return !mbedtls_pk_setup(&ctx,mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY)) &&
    !mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1,mbedtls_pk_ec(ctx),randomBytes,nullptr);}
};
struct Cert {
  mbedtls_x509write_cert crt; mbedtls_mpi serial;
  Cert(){mbedtls_x509write_crt_init(&crt);mbedtls_mpi_init(&serial);}
  ~Cert(){mbedtls_x509write_crt_free(&crt);mbedtls_mpi_free(&serial);}
};
struct Identity {char root[900],leaf[1250],key[300];};
struct Password {uint8_t salt[16],digest[32];};
portMUX_TYPE printLock=portMUX_INITIALIZER_UNLOCKED;
char trustId[17]={};
uint8_t cached[32]; bool cacheReady=false;
bool constantEqual(const uint8_t *a,const uint8_t *b,size_t n){
  unsigned diff=0;for(size_t i=0;i<n;++i)diff|=a[i]^b[i];return diff==0;
}
bool derive(const uint8_t *data,size_t n,const uint8_t *salt,uint8_t *digest){
  mbedtls_md_context_t md;mbedtls_md_init(&md);
  int result=mbedtls_md_setup(&md,mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),1);
  if(!result)result=mbedtls_pkcs5_pbkdf2_hmac(&md,data,n,salt,16,100000,32,digest);
  mbedtls_md_free(&md);return result==0;
}
bool signCert(Key &subject,Key &issuer,const String &subjectName,const String &issuerName,
              const uint8_t *san,size_t sanLen,char *pem,size_t size) {
  Cert c;
  mbedtls_x509write_crt_set_version(&c.crt,MBEDTLS_X509_CRT_VERSION_3);
  mbedtls_x509write_crt_set_md_alg(&c.crt,MBEDTLS_MD_SHA256);
  mbedtls_x509write_crt_set_subject_key(&c.crt,&subject.ctx);
  mbedtls_x509write_crt_set_issuer_key(&c.crt,&issuer.ctx);
  const int usage=san ? MBEDTLS_X509_KU_DIGITAL_SIGNATURE :
      MBEDTLS_X509_KU_KEY_CERT_SIGN | MBEDTLS_X509_KU_CRL_SIGN;
  if(mbedtls_mpi_fill_random(&c.serial,16,randomBytes,nullptr) ||
     mbedtls_x509write_crt_set_serial(&c.crt,&c.serial) ||
     mbedtls_x509write_crt_set_subject_name(&c.crt,subjectName.c_str()) ||
     mbedtls_x509write_crt_set_issuer_name(&c.crt,issuerName.c_str()) ||
     mbedtls_x509write_crt_set_validity(&c.crt,"20260101000000","20351231235959") ||
     mbedtls_x509write_crt_set_basic_constraints(&c.crt,!san,san?-1:0) ||
     mbedtls_x509write_crt_set_key_usage(&c.crt,usage) ||
     mbedtls_x509write_crt_set_subject_key_identifier(&c.crt) ||
     mbedtls_x509write_crt_set_authority_key_identifier(&c.crt))return false;
  if(san && mbedtls_x509write_crt_set_extension(&c.crt,MBEDTLS_OID_SUBJECT_ALT_NAME,
       MBEDTLS_OID_SIZE(MBEDTLS_OID_SUBJECT_ALT_NAME),0,san,sanLen))return false;
  return !mbedtls_x509write_crt_pem(&c.crt,(uint8_t*)pem,size,randomBytes,nullptr);
}
bool loadIdentity(Identity &id){
  Preferences p;return p.begin("helminer",true) && p.getBytesLength("tlsid")==sizeof id &&
    p.getBytes("tlsid",&id,sizeof id)==sizeof id &&
    memchr(id.key,0,sizeof id.key) && memchr(id.leaf,0,sizeof id.leaf) && memchr(id.root,0,sizeof id.root);
}
}
String localMinerName(){
  char name[24];uint8_t mac[6];WiFi.macAddress(mac);
  snprintf(name,sizeof name,"helminer-%02x%02x%02x",mac[3],mac[4],mac[5]);return name;
}
bool localTlsEnabled(){Preferences p;return p.begin("helminer",true) && p.getBool("tls",false);}
bool localPasswordEnabled(){Preferences p;return p.begin("helminer",true) && p.isKey("webpass");}
bool useLocalTls(bool on){
  if(!on && localPasswordEnabled())return false;
  Preferences p;return p.begin("helminer",false) && p.putBool("tls",on);
}
bool prepareLocalCert(const HelMinerSettings &s){
  std::unique_ptr<Identity> id(new(std::nothrow) Identity{});
  if(!id)return false;
  Key root,leaf;
  String name=localMinerName()+".local",issuer="CN="+localMinerName()+" Local Root";
  uint8_t names[260]={};size_t used=0;
  for(const char *dns:{name.c_str(),(const char*)s.host,(const char*)s.tlsHost}){
    size_t len=strlen(dns);if(!len)continue;
    if(len>95 || used+2+len>sizeof names-6)return false;
    names[used++]=0x82;names[used++]=len;memcpy(names+used,dns,len);used+=len;
  }
  names[used++]=0x87;names[used++]=4;
  auto ip=WiFi.localIP();for(unsigned i=0;i<4;++i)names[used++]=ip[i];
  uint8_t san[264]={0x30};size_t pos=1;
  if(used>=128)san[pos++]=0x81;san[pos++]=used;
  memcpy(san+pos,names,used);
  if(!root.generate() || !leaf.generate() ||
     !signCert(root,root,issuer,issuer,nullptr,0,id->root,sizeof id->root) ||
     !signCert(leaf,root,"CN="+name,issuer,san,pos+used,id->leaf,sizeof id->leaf) ||
     mbedtls_pk_write_key_pem(&leaf.ctx,(uint8_t*)id->key,sizeof id->key))return false;
  Preferences p;bool ok=p.begin("helminer",false) && p.putBytes("tlsid",id.get(),sizeof *id)==sizeof *id;
  memset(id->key,0,sizeof id->key);
  return ok;
}
String localRootCert(){
  std::unique_ptr<Identity> id(new(std::nothrow) Identity{});
  return id && loadIdentity(*id) ? String(id->root) : String();
}
String localFingerprint(){
  String pem=localRootCert();if(!pem.length())return "";
  mbedtls_x509_crt cert;mbedtls_x509_crt_init(&cert);char hex[65]={};
  if(!mbedtls_x509_crt_parse(&cert,(const uint8_t*)pem.c_str(),pem.length()+1)){
    uint8_t digest[32];mbedtls_sha256_ret(cert.raw.p,cert.raw.len,digest,0);
    for(unsigned i=0;i<32;++i)snprintf(hex+2*i,3,"%02X",digest[i]);
  }
  mbedtls_x509_crt_free(&cert);
  portENTER_CRITICAL(&printLock);memcpy(trustId,hex,16);portEXIT_CRITICAL(&printLock);return String(hex);
}
void readTrustId(char out[17]){
  portENTER_CRITICAL(&printLock);memcpy(out,trustId,17);portEXIT_CRITICAL(&printLock);
}
bool startLocalTls(httpd_handle_t *handle,const httpd_config_t &cfg){
  std::unique_ptr<Identity> id(new(std::nothrow) Identity{});
  if(!id || !loadIdentity(*id))return false;
  httpd_ssl_config_t tls=HTTPD_SSL_CONFIG_DEFAULT();
  tls.httpd=cfg;tls.httpd.open_fn=nullptr;tls.httpd.max_open_sockets=2;
  tls.cacert_pem=(uint8_t*)id->leaf;tls.cacert_len=strlen(id->leaf)+1;
  tls.prvtkey_pem=(uint8_t*)id->key;tls.prvtkey_len=strlen(id->key)+1;
  return httpd_ssl_start(handle,&tls)==ESP_OK;
}
bool setLocalPassword(const char *value){
  Preferences p;if(!p.begin("helminer",false))return false;
  Password pw{};bool ok=false;
  if(!*value)ok=!p.isKey("webpass") || p.remove("webpass");
  else{
    esp_fill_random(pw.salt,sizeof pw.salt);
    ok=derive((const uint8_t*)value,strlen(value),pw.salt,pw.digest) &&
       p.putBytes("webpass",&pw,sizeof pw)==sizeof pw;
  }
  if(ok)cacheReady=false;return ok;
}
bool authorizeLocal(httpd_req_t *r){
  Preferences prefs;
  // All protected handlers run sequentially on the active HTTP(S) task.
  if(!prefs.begin("helminer",true)){httpd_resp_set_status(r,"503 Service Unavailable");httpd_resp_sendstr(r,"Gerätespeicher nicht lesbar");return false;}
  if(!prefs.isKey("webpass"))return true;
  char header[192]={};uint8_t digest[32];
  bool supplied=httpd_req_get_hdr_value_str(r,"Authorization",header,sizeof header)==ESP_OK &&
    !strncmp(header,"Basic ",6);
  static uint64_t retryMs=0;uint64_t now=esp_timer_get_time()/1000;
  if(supplied){
    mbedtls_sha256_ret((uint8_t*)header,strlen(header),digest,0);
    if(cacheReady && constantEqual(digest,cached,32))return true;
    if(now>=retryMs){
      unsigned char raw[136]={};size_t n=0;Password pw{};uint8_t test[32];
      if(!mbedtls_base64_decode(raw,sizeof raw,&n,(uint8_t*)header+6,strlen(header+6)) &&
         n>9 && !memcmp(raw,"helminer:",9) && prefs.getBytesLength("webpass")==sizeof pw &&
         prefs.getBytes("webpass",&pw,sizeof pw)==sizeof pw && derive(raw+9,n-9,pw.salt,test) &&
         constantEqual(test,pw.digest,32)){memcpy(cached,digest,32);cacheReady=true;return true;}
      retryMs=now+3000;
    }
  }
  httpd_resp_set_status(r,"401 Unauthorized");
  httpd_resp_set_hdr(r,"WWW-Authenticate","Basic realm=\"HelMiner\", charset=\"UTF-8\"");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");httpd_resp_sendstr(r,"HelMiner-Anmeldung erforderlich.");return false;
}
#endif
