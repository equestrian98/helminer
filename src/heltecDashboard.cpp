#ifdef HELTEC_WIFI_LORA_32_V4
#include "heltecDashboard.h"
#include "helLocal.h"
#include "helPower.h"
#include "helSwarm.h"
#include <ESPmDNS.h>
#include <Preferences.h>
#include "heltecHistory.h"
#include "heltecPools.h"
#include "heltecPrograms.h"
#include "helMinerDevice.h"
#include "helMinerBootLogo.h"
#include "heltecWebPage.h"
#include "helPaper.h"
#include "stratum.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_timer.h>
#include <lwip/sockets.h>
#include <memory>

namespace {
HeltecHistory history;
struct Stats {
  HeltecLink link = HeltecLink::Connecting;
  uint32_t jobs = 0;
  double assigned = 0, sessionBest = 0, best = 0;
} stats;
portMUX_TYPE dataLock = portMUX_INITIALIZER_UNLOCKED;
httpd_handle_t server;
bool saving;
bool nativeTls=false;
bool mdnsStarted=false;

esp_err_t plain(httpd_req_t *r, const char *status, const char *message) {
  httpd_resp_set_status(r,status);
  httpd_resp_set_type(r,"text/plain; charset=utf-8");
  return httpd_resp_sendstr(r,message);
}
esp_err_t indexPage(httpd_req_t *r) {
  httpd_resp_set_type(r,"text/html; charset=utf-8");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  httpd_resp_set_hdr(r,"X-Frame-Options","DENY");
  httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'none'; img-src blob:; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; frame-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'");
  return httpd_resp_send(r,heltecPage,sizeof heltecPage-1);
}
esp_err_t jsonResponse(httpd_req_t *r, const JsonDocument &doc) {
  if (doc.overflowed()) return plain(r,"503 Service Unavailable","Speicher belegt");
  String text;
  if (!text.reserve(measureJson(doc)+1)) return plain(r,"503 Service Unavailable","Speicher belegt");
  serializeJson(doc,text);
  httpd_resp_set_type(r,"application/json");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  return httpd_resp_send(r,text.c_str(),text.length());
}
esp_err_t statusPage(httpd_req_t *r) {
  std::unique_ptr<HeltecHistory> h(new(std::nothrow) HeltecHistory);
  if (!h) return plain(r,"503 Service Unavailable","Speicher belegt");
  Stats sample;
  portENTER_CRITICAL(&dataLock);
  *h = history;
  sample = stats;
  portEXIT_CRITICAL(&dataLock);
  StaticJsonDocument<1536> d;
  const uint64_t ms = esp_timer_get_time()/1000;
  static const uint32_t bootId=esp_random();
  d["shunt"]=shuntMilliOhms();d["nativeTls"]=nativeTls;d["boot"]=bootId; d["ms"]=ms; d["end"]=h->lastEnd;
  if (h->ready) d["rate"]=h->current;
  if (std::isfinite(h->temperature)) d["temp"]=h->temperature;
  auto means=d.createNestedArray("means");
  for (unsigned buckets : {6u,60u,360u}) {
    if (h->count >= buckets) means.add(h->mean(buckets)); else means.add(nullptr);
  }
  uint32_t accepted,rejected,stale,duplicate,low;
  heltecShareCounts(accepted,rejected);
  heltecRejectReasons(stale,duplicate,low);
  d["found"]=heltecSharesFound(); d["totalOk"]=lifetimeShares(); d["ok"]=accepted; d["reject"]=rejected; d["stale"]=stale; d["duplicate"]=duplicate; d["low"]=low;
  d["jobs"]=sample.jobs; d["diff"]=sample.assigned; d["best"]=sample.best; d["session"]=sample.sessionBest;
  d["state"]=(int)sample.link; d["active"]=heltecPools().active;
  const auto &pool=heltecPools().profiles[heltecPools().active];
  d["host"]=pool.host; d["port"]=pool.port;
  d["ip"]=WiFi.localIP().toString(); d["rssi"]=WiFi.RSSI(); d["cpu"]=getCpuFrequencyMhz();
  d["heap"]=ESP.getFreeHeap(); d["minHeap"]=ESP.getMinFreeHeap();
  httpd_resp_set_type(r,"application/json");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  String prefix;
  if (!prefix.reserve(measureJson(d)+18) || d.overflowed()) return plain(r,"503 Service Unavailable","Speicher belegt");
  serializeJson(d,prefix); prefix.remove(prefix.length()-1); prefix += ",\"history\":[";
  if (httpd_resp_send_chunk(r,prefix.c_str(),prefix.length())!=ESP_OK) return ESP_FAIL;
  char chunk[400]; unsigned used=0;
  for (unsigned i=0;i<h->count;++i) {
    const auto &pt=h->fromOldest(i);
    if (sizeof chunk-used < 150) {
      if (httpd_resp_send_chunk(r,chunk,used)!=ESP_OK) return ESP_FAIL;
      used=0;
    }
    char temp[18]="null";
    if (std::isfinite(pt.temp)) snprintf(temp,sizeof temp,"%.1f",pt.temp);
    const auto &op = pt.operating;
    char operating[128] = "null,null,null,null,null,null,null,null";
    if (op.valid) {
      char rssi[8] = "null", battery[8] = "null";
      if (op.rssi < 0) snprintf(rssi,sizeof rssi,"%d",int(op.rssi));
      if (op.batteryMv >= 100) snprintf(battery,sizeof battery,"%u",unsigned(op.batteryMv));
      char watts[18]="null",amps[18]="null";
      if(std::isfinite(op.watts))snprintf(watts,sizeof watts,"%.4f",op.watts);
      if(std::isfinite(op.amps))snprintf(amps,sizeof amps,"%.5f",op.amps);
      snprintf(operating,sizeof operating,"%s,%s,%u,%lu,%lu,%lu,%s,%s",battery,rssi,unsigned(op.heapKiB),
               (unsigned long)op.accepted,(unsigned long)op.rejected,(unsigned long)op.jobs,watts,amps);
    }
    int n=snprintf(chunk+used,sizeof chunk-used,"%s[%.2f,%s,%s]",i?",":"",pt.rate,temp,operating);
    if (n<0 || (unsigned)n>=sizeof chunk-used) return ESP_FAIL;
    used += n;
  }
  memcpy(chunk+used,"]}",2);
  if (httpd_resp_send_chunk(r,chunk,used+2)!=ESP_OK) return ESP_FAIL;
  return httpd_resp_sendstr_chunk(r,nullptr);
}
esp_err_t readProfiles(httpd_req_t *r) {
  StaticJsonDocument<1200> doc;
  doc["active"]=heltecPools().active;
  auto profiles=doc.createNestedArray("profiles");
  for (const auto &pool : heltecPools().profiles) {
    auto p=profiles.createNestedObject();
    p["host"]=pool.host; p["port"]=pool.port; p["user"]=pool.user; p["hasPassword"]=pool.password[0]!=0;
  }
  return jsonResponse(r,doc);
}
bool safeField(JsonVariantConst value, char *dest, size_t capacity, bool empty) {
  if (!value.is<const char *>()) return false;
  const auto field=value.as<JsonString>();
  const size_t len=field.size();
  if ((!empty && !len) || len>=capacity || strlen(field.c_str())!=len) return false;
  for (size_t i=0;i<len;++i) {
    const unsigned char c=field.c_str()[i];
    if (c<32 || c>126) return false;
  }
  memcpy(dest,field.c_str(),len+1);
  return true;
}
bool validPoolHost(const char *hostname) {
  size_t label=0;
  for (const char *p=hostname; *p; ++p) {
    if (*p=='.') { if (!label || p[-1]=='-') return false; label=0; continue; }
    if (!(isalnum((unsigned char)*p) || (*p=='-' && label))) return false;
    if (++label>63) return false;
  }
  return label && hostname[strlen(hostname)-1]!='-';
}
esp_err_t readDisplay(httpd_req_t *r) {
  uint32_t revision;
  const HeltecPrograms p = heltecPrograms(revision);
  StaticJsonDocument<1024> doc;
  doc["automatic"] = bool(p.automatic);
  doc["seconds"] = p.seconds;
  auto lines = doc.createNestedArray("lines");
  for (const auto &line : p.lines) lines.add(line);
  auto dwell = doc.createNestedArray("dwell");
  for (uint8_t seconds : p.dwell) dwell.add(seconds);
  auto order = doc.createNestedArray("order");
  for (unsigned i = 0; i < p.count; ++i) order.add(p.order[i]);
  return jsonResponse(r, doc);
}
esp_err_t writeDisplay(httpd_req_t *r, const JsonDocument &doc) {
  if (!doc["automatic"].is<bool>() || !doc["seconds"].is<uint8_t>() || !doc["order"].is<JsonArrayConst>())
    return plain(r, "400 Bad Request", "Modus, Zeit und Reihenfolge prüfen.");
  const auto order = doc["order"].as<JsonArrayConst>();
  if (order.size() > programCount) return plain(r, "400 Bad Request", "Zu viele Seiten.");
  uint32_t revision;
  HeltecPrograms p = heltecPrograms(revision);
  if (doc.containsKey("lines")) {
    const auto lines = doc["lines"].as<JsonArrayConst>();
    if (lines.size() != 3) return plain(r, "400 Bad Request", "Drei Textzeilen erwartet.");
    unsigned i = 0;
    for (JsonVariantConst item : lines) {
      const JsonString line = item.as<JsonString>();
      if (!line || line.size() >= sizeof p.lines[i] || !validTextLine(line.c_str(), line.size()))
        return plain(r, "400 Bad Request", "Text prüfen: maximal 18 Zeichen pro Zeile, lateinische Schrift.");
      memcpy(p.lines[i++], line.c_str(), line.size() + 1);
    }
  }
  p.automatic = doc["automatic"].as<bool>();
  p.seconds = doc["seconds"];
  if (doc.containsKey("dwell")) {
    const auto dwell = doc["dwell"].as<JsonArrayConst>();
    if (dwell.size() != programCount && dwell.size() != 11) return plain(r, "400 Bad Request", "Seitenzeiten prüfen.");
    unsigned i = 0;
    for (JsonVariantConst item : dwell) {
      if (!item.is<uint8_t>()) return plain(r, "400 Bad Request", "Ungültige Seitenzeit.");
      p.dwell[i++] = item.as<uint8_t>();
    }
  }
  p.count = 0;
  for (JsonVariantConst item : order) {
    if (!item.is<uint8_t>()) return plain(r, "400 Bad Request", "Ungültige Seite.");
    p.order[p.count++] = item.as<uint8_t>();
  }
  if (!validPrograms(p)) return plain(r, "400 Bad Request", "Seiten und Anzeigedauer prüfen.");
  if (!saveHeltecPrograms(p)) return plain(r, "500 Internal Server Error", "Anzeige konnte nicht gespeichert werden.");
  auditEvent("Info","Anzeigeprogramme gespeichert");
  return plain(r, "200 OK", "Anzeige gespeichert. Die Auswahl gilt im Durchlauf.");
}
esp_err_t readSystem(httpd_req_t *r) {
  StaticJsonDocument<2400> doc;
  fillHardware(doc);
  return jsonResponse(r,doc);
}
esp_err_t readAudit(httpd_req_t *r) {
  DynamicJsonDocument doc(8192);
  fillAudit(doc);
  return jsonResponse(r,doc);
}
esp_err_t readDeviceSettings(httpd_req_t *r) {
  StaticJsonDocument<1024> d;
  const auto c=helMinerSettings();
  d["hostname"]=c.host; d["tlsHost"]=c.tlsHost; d["brightness"]=c.brightness;
  d["exportMode"]=c.exportMode; d["customLogo"]=bool(c.customLogo);
  char logo[257]{};
  if (c.customLogo) for (unsigned i=0;i<128;++i) snprintf(logo+2*i,3,"%02x",c.logo[i]);
  d["logo"]=logo;
  char standard[257];
  for (unsigned i = 0; i < sizeof helMinerBootLogo; ++i)
    snprintf(standard + 2*i, 3, "%02x", helMinerBootLogo[i]);
  d["defaultLogo"] = standard;
  return jsonResponse(r,d);
}
bool readHost(JsonVariantConst v, char *dest, size_t size) {
  if (!safeField(v,dest,size,true) || (*dest && !validPoolHost(dest))) return false;
  for (char *p=dest;*p;++p) *p=tolower((unsigned char)*p);
  return true;
}
int hexDigit(char c) {
  if(c>='0' && c<='9') return c-'0';
  if(c>='a' && c<='f') return c-'a'+10;
  return -1;
}
esp_err_t writeDevice(httpd_req_t *r,const JsonDocument &d) {
  auto c=helMinerSettings();
  if(!readHost(d["hostname"],c.host,sizeof c.host) || !readHost(d["tlsHost"],c.tlsHost,sizeof c.tlsHost))
    return plain(r,"400 Bad Request","DNS-Namen ohne Protokoll, Port oder Pfad eintragen.");
  if(!d["brightness"].is<uint8_t>() || d["brightness"].as<unsigned>()<1 || d["brightness"].as<unsigned>()>100 ||
     !d["exportMode"].is<uint8_t>() || d["exportMode"].as<unsigned>()>3)
    return plain(r,"400 Bad Request","Helligkeit oder Exportziel prüfen.");
  c.brightness=d["brightness"]; c.exportMode=d["exportMode"];
  if(d.containsKey("logo")) {
    const JsonString logo=d["logo"].as<JsonString>();
    if(!logo || (logo.size()!=0 && logo.size()!=256)) return plain(r,"400 Bad Request","Logo-Daten prüfen.");
    c.customLogo=logo.size()!=0;
    if (c.customLogo) for(unsigned i=0;i<sizeof c.logo;++i) {
      const int hi=hexDigit(logo.c_str()[2*i]), lo=hexDigit(logo.c_str()[2*i+1]);
      if(hi<0 || lo<0) return plain(r,"400 Bad Request","Ungültiges Logo.");
      c.logo[i]=(hi<<4)|lo;
    }
  }
  if(!saveHelMiner(c)) {auditEvent("Fehler","Geräteeinstellungen nicht gespeichert");return plain(r,"500 Internal Server Error","Speichern fehlgeschlagen.");}
  auditEvent("Info","Geräteeinstellungen gespeichert");
  return plain(r,"200 OK","Gespeichert. Helligkeit und Zugriff gelten sofort, das Bootlogo beim nächsten Start.");
}
float currentRate(){
  portENTER_CRITICAL(&dataLock);float rate=history.current;portEXIT_CRITICAL(&dataLock);return rate;
}
esp_err_t paperPage(httpd_req_t *r){
  httpd_resp_set_type(r,"text/html; charset=utf-8");
  httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'none'; style-src 'unsafe-inline'; frame-ancestors 'self'; base-uri 'none'");
  return httpd_resp_send(r,helPaper,sizeof helPaper-1);
}
esp_err_t readSwarm(httpd_req_t *r){
  DynamicJsonDocument d(8500);swarmStatus(d,currentRate());return jsonResponse(r,d);
}
esp_err_t certDownload(httpd_req_t *r){
  String pem=localRootCert();if(!pem.length())return plain(r,"404 Not Found","Zuerst Zertifikat erstellen.");
  httpd_resp_set_type(r,"application/x-x509-ca-cert");
  httpd_resp_set_hdr(r,"Content-Disposition","attachment; filename=HelMiner-LAN.crt");
  return httpd_resp_send(r,pem.c_str(),pem.length());
}
esp_err_t readAccess(httpd_req_t *r){
  StaticJsonDocument<640> d;
  d["tls"]=nativeTls;d["name"]=localMinerName()+".local";d["password"]=localPasswordEnabled();
  d["fingerprint"]=localFingerprint();d["shunt"]=shuntMilliOhms();
  return jsonResponse(r,d);
}
esp_err_t writeAccess(httpd_req_t *r,const JsonDocument &d){
  String op=d["action"]|"";
  if(op=="cert"){
    if(nativeTls)return plain(r,"400 Bad Request","Zum Ersetzen zuerst auf HTTP umstellen.");
    if(!prepareLocalCert(helMinerSettings()))return plain(r,"500 Internal Server Error","Zertifikat konnte nicht erstellt werden.");
    Serial.println("HelMiner CA SHA-256: "+localFingerprint());
  }else if(op=="https" || op=="http"){
    bool enable=op=="https";
    if(enable && !localRootCert().length())return plain(r,"400 Bad Request","Zuerst Gerätezertifikat erstellen.");
    if(!useLocalTls(enable))return plain(r,"400 Bad Request","Zuerst Webpasswort entfernen oder Speicher prüfen.");
    saving=true;schedulePoolRestart();
  }else if(op=="password"){
    JsonString pass=d["value"].as<JsonString>();
    if(!nativeTls || !pass || strlen(pass.c_str())!=pass.size() || (pass.size() && pass.size()<12) || pass.size()>96)
      return plain(r,"400 Bad Request","Geräte-HTTPS aktivieren. Passwort: 12 bis 96 Bytes oder leer zum Entfernen.");
    if(!setLocalPassword(pass.c_str()))return plain(r,"500 Internal Server Error","Passwort nicht gespeichert.");
    // Refresh LAN visibility immediately after changing access policy.
    refreshSwarm();
  }else if(op=="shunt"){
    if(!d["value"].is<int>() || !configureShunt(d["value"]))return plain(r,"400 Bad Request","Shunt-Auswahl prüfen.");
  }else if(op=="swarm"){
    if(!d["role"].is<unsigned>() || !configureSwarm(d["role"],d["code"]|""))
      return plain(r,"400 Bad Request","Rolle und Gruppencode prüfen.");
  }else return plain(r,"400 Bad Request","Aktion unbekannt.");
  auditEvent("Info","Zugriff oder Geräteoption geändert");
  return plain(r,"200 OK",saving?"Gespeichert. Miner startet neu.":"Gespeichert.");
}
enum class WriteArea { Pool, Display, Device, Access };
esp_err_t writeSettings(httpd_req_t *r, WriteArea area) {
  char header[96];
  if (httpd_req_get_hdr_value_str(r,"Content-Type",header,sizeof header)!=ESP_OK ||
      strcmp(header,"application/json")!=0) return plain(r,"415 Unsupported Media Type","JSON erforderlich.");
  const String address=WiFi.localIP().toString();
  char authority[104], origin[114];
  auto access=helMinerSettings();
  String mdns=localMinerName()+".local";
  if (httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof origin)!=ESP_OK ||
      httpd_req_get_hdr_value_str(r,"Host",authority,sizeof authority)!=ESP_OK ||
      !([&]{
        if(nativeTls && strncmp(origin,"https://",8))return false;
        if(allowedWebOrigin(origin,authority,address.c_str(),access))return true;
        if(nativeTls && !strncmp(origin,"https://",8)){
          for(const char *candidate:{mdns.c_str(),address.c_str(),(const char*)access.host}){
            strlcpy(access.tlsHost,candidate,sizeof access.tlsHost);
            if(nativeTls && strncmp(origin,"https://",8))return false;
        if(allowedWebOrigin(origin,authority,address.c_str(),access))return true;
          }
        }else if(!nativeTls){strlcpy(access.host,mdns.c_str(),sizeof access.host);return allowedWebOrigin(origin,authority,address.c_str(),access);}
        return false;
      })())
    return plain(r,"403 Forbidden","Zuerst über die OLED-IP den DNS-Namen in Einstellungen freigeben.");
  if (!r->content_len || r->content_len>1536) return plain(r,"400 Bad Request","Ungültige Eingabe.");
  if (saving) return plain(r,"409 Conflict","Neustart läuft.");
  static uint64_t nextAttempt=0;
  const uint64_t now=esp_timer_get_time()/1000;
  if (now<nextAttempt) return plain(r,"429 Too Many Requests","Bitte einige Sekunden warten.");
  char input[1537];
  size_t read=0;
  while (read<r->content_len) {
    const int n=httpd_req_recv(r,input+read,r->content_len-read);
    if (n<=0) return ESP_FAIL;
    read += n;
  }
  input[read]=0;
  StaticJsonDocument<1200> doc;
  if (deserializeJson(doc,input,read)) return plain(r,"400 Bad Request","Ungültiges JSON.");
  char pin[12]; snprintf(pin,sizeof pin,"%06lu",(unsigned long)heltecPoolPin());
  const JsonString entered = doc["pin"].as<JsonString>();
  if (!entered || entered.size() != 6 || memcmp(entered.c_str(), pin, 6) != 0) {
    nextAttempt=now+3000;
    auditEvent("Warnung","Web-PIN abgelehnt");
    return plain(r,"403 Forbidden","PIN auf dem OLED prüfen.");
  }
  if (area==WriteArea::Access) return writeAccess(r,doc);
  if (area==WriteArea::Display) return writeDisplay(r,doc);
  if (area==WriteArea::Device) return writeDevice(r,doc);
  if (!doc["mode"].is<int>() || !doc["port"].is<int>()) return plain(r,"400 Bad Request","Profil und Port prüfen.");
  const int mode=doc["mode"], port=doc["port"];
  if (mode<0 || mode>1 || port<1 || port>65535) return plain(r,"400 Bad Request","Ungültiges Profil oder Port.");
  HeltecPools next=heltecPools();
  const HeltecPool &old=heltecPools().profiles[mode];
  HeltecPool &p=next.profiles[mode];
  if (!safeField(doc["host"],p.host,sizeof p.host,false) || !validPoolHost(p.host) ||
      !safeField(doc["user"],p.user,sizeof p.user,false))
    return plain(r,"400 Bad Request","Host und Stratum-Benutzer prüfen.");
  p.port=port;
  if (doc.containsKey("password")) {
    if (!safeField(doc["password"],p.password,sizeof p.password,true)) return plain(r,"400 Bad Request","Poolpasswort prüfen.");
  } else if (old.password[0] && (strcasecmp(old.host,p.host) || old.port!=port || strcmp(old.user,p.user))) {
    return plain(r,"400 Bad Request","Für den geänderten Zugang ein Passwort setzen oder ausdrücklich leer lassen.");
  }
  next.active=mode;
  if (!saveHeltecPools(next)) return plain(r,"500 Internal Server Error","Profil konnte nicht gespeichert werden.");
  auditEvent("Info","Poolprofil gespeichert, Neustart angefordert");
  saving=true;
  const auto result=plain(r,"200 OK","Profil gespeichert. Heltec startet neu.");
  schedulePoolRestart();
  return result;
}
esp_err_t writePoolSettings(httpd_req_t *r) { return writeSettings(r, WriteArea::Pool); }
esp_err_t writeDisplaySettings(httpd_req_t *r) { return writeSettings(r, WriteArea::Display); }
esp_err_t writeDeviceSettings(httpd_req_t *r) { return writeSettings(r, WriteArea::Device); }
esp_err_t stationSocket(httpd_handle_t, int fd) {
  sockaddr_storage local{};
  socklen_t length = sizeof local;
  if (getsockname(fd, (sockaddr *)&local, &length) != 0) return ESP_FAIL;
  const uint32_t station = WiFi.localIP();
  if (!station) return ESP_FAIL;
  if (local.ss_family == AF_INET) {
    const auto &address = reinterpret_cast<const sockaddr_in &>(local);
    return address.sin_addr.s_addr == station ? ESP_OK : ESP_FAIL;
  }
#if LWIP_IPV6
  if (local.ss_family == AF_INET6) {
    const auto &address = reinterpret_cast<const sockaddr_in6 &>(local);
    static const uint8_t mappedPrefix[12] = {0,0,0,0,0,0,0,0,0,0,0xff,0xff};
    if (memcmp(address.sin6_addr.s6_addr, mappedPrefix, sizeof mappedPrefix) == 0 &&
        memcmp(&address.sin6_addr.s6_addr[12], &station, sizeof station) == 0) return ESP_OK;
  }
#endif
  return ESP_FAIL;
}
esp_err_t writeLocalAccess(httpd_req_t *r){return writeSettings(r,WriteArea::Access);}
using PageHandler=esp_err_t(*)(httpd_req_t*);
template<PageHandler handler> esp_err_t guarded(httpd_req_t *r){
  if(stationSocket(r->handle,httpd_req_to_sockfd(r))!=ESP_OK)return plain(r,"403 Forbidden","Nur im Heimnetz.");
  return authorizeLocal(r)?handler(r):ESP_OK;
}
} // namespace

void recordDashboardRate(uint32_t work,uint32_t elapsed) {
  const float temp=temperatureRead();
  const uint64_t ms=esp_timer_get_time()/1000;
  // Only the monitor task writes history and drives the VBAT ADC.
  HeltecOperatingPoint point;
  if (history.completesBucket(elapsed)) {
    point.batteryMv = sampleBatteryMillivolts();
    sampleShunt(point.watts,point.amps);
    point.heapKiB = ESP.getFreeHeap() / 1024;
    point.rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
    heltecShareCounts(point.accepted,point.rejected);
    point.valid = true;
  }
  portENTER_CRITICAL(&dataLock);
  point.jobs = stats.jobs;
  history.add(ms,elapsed,work,temp,point);
  portEXIT_CRITICAL(&dataLock);
}
void dashboardLink(HeltecLink state) {
  portENTER_CRITICAL(&dataLock); const auto old=stats.link; stats.link=state;
  if (state==HeltecLink::Connecting || state==HeltecLink::Authorizing) stats.assigned=0;
  portEXIT_CRITICAL(&dataLock);
  if (old!=state) {
    if (state==HeltecLink::Refused) auditEvent("Fehler","Pool-Anmeldung abgelehnt");
    if (state==HeltecLink::Authorized) auditEvent("Info","Pool-Anmeldung erfolgreich");
    if (state==HeltecLink::Connecting && old==HeltecLink::Authorized) auditEvent("Warnung","Pool-Verbindung verloren");
  }
}
void dashboardJob() { portENTER_CRITICAL(&dataLock); ++stats.jobs; portEXIT_CRITICAL(&dataLock); }
void dashboardDifficulty(double d) { portENTER_CRITICAL(&dataLock); stats.assigned=d; portEXIT_CRITICAL(&dataLock); }
void dashboardBest(double d) {
  portENTER_CRITICAL(&dataLock);
  if (d>stats.best) stats.best=d;
  if (d>stats.sessionBest) stats.sessionBest=d;
  portEXIT_CRITICAL(&dataLock);
}
void dashboardRestoredBest(double d) {
  portENTER_CRITICAL(&dataLock); if (d>stats.best) stats.best=d; portEXIT_CRITICAL(&dataLock);
}
// A physically connected owner can restore the web access mode even when TLS cannot start.
static void checkUsbWebRecovery(){
  static char line[32];static unsigned length;static bool discard;
  for(int i=0;i<48 && Serial.available();++i){
    int ch=Serial.read();if(ch<0)return;
    if(ch=='\r')continue;
    if(ch!='\n'){if(length+1<sizeof line)line[length++]=char(ch);else discard=true;continue;}
    line[length]=0;
    char expected[32];snprintf(expected,sizeof expected,"HELMINER WEB RESET %06lu",(unsigned long)heltecPoolPin());
    bool recover=!discard && heltecPoolPin()>=100000 && !strcmp(line,expected);
    length=0;discard=false;
    if(recover){
      Preferences p;
      if(p.begin("helminer",false) && p.putBool("tls",false) && (!p.isKey("webpass") || p.remove("webpass"))){
        Serial.println("HELMINER WEB RESET OK");schedulePoolRestart();
      }else Serial.println("HELMINER WEB RESET FEHLER");
    }
  }
}
void updateHeltecDashboard(bool portalActive) {
  checkUsbWebRecovery();
  static uint32_t lastAttempt;
  static bool retryPending;
  const bool online=!portalActive && WiFi.status()==WL_CONNECTED && (uint32_t)WiFi.localIP();
  swarmRun(online,currentRate(),nativeTls);
  if (!online) {
    if(mdnsStarted){MDNS.end();mdnsStarted=false;}
    if (server) { auditEvent("Warnung","Heimnetzverbindung unterbrochen"); if(nativeTls)httpd_ssl_stop(server);else httpd_stop(server); server = nullptr; }
    retryPending = false;
    return;
  }
  if (server || (retryPending && millis() - lastAttempt < 5000)) return;
  lastAttempt = millis();
  retryPending = true;
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.stack_size = 11264;
  cfg.max_uri_handlers = 16;
  cfg.stack_size = 16384;
  cfg.max_open_sockets = 3;
  cfg.lru_purge_enable = true;
  cfg.recv_wait_timeout = cfg.send_wait_timeout = 2;
  cfg.open_fn = stationSocket;
  httpd_handle_t newServer = nullptr;
  nativeTls=localTlsEnabled() || localPasswordEnabled();
  if(nativeTls ? !startLocalTls(&newServer,cfg) : httpd_start(&newServer,&cfg)!=ESP_OK)return;
  const httpd_uri_t routes[] = {
    {"/api/access",HTTP_GET,guarded<readAccess>,nullptr},
    {"/api/access",HTTP_POST,guarded<writeLocalAccess>,nullptr},
    {"/helminer.crt",HTTP_GET,guarded<certDownload>,nullptr},
    {"/whitepaper",HTTP_GET,guarded<paperPage>,nullptr},
    {"/api/swarm",HTTP_GET,guarded<readSwarm>,nullptr},
    {"/",HTTP_GET,guarded<indexPage>,nullptr},
    {"/api/stats",HTTP_GET,guarded<statusPage>,nullptr},
    {"/api/pools",HTTP_GET,guarded<readProfiles>,nullptr},
    {"/api/pools",HTTP_POST,guarded<writePoolSettings>,nullptr},
    {"/api/display",HTTP_GET,guarded<readDisplay>,nullptr},
    {"/api/display",HTTP_POST,guarded<writeDisplaySettings>,nullptr},
    {"/api/system",HTTP_GET,guarded<readSystem>,nullptr},
    {"/api/audit",HTTP_GET,guarded<readAudit>,nullptr},
    {"/api/settings",HTTP_GET,guarded<readDeviceSettings>,nullptr},
    {"/api/settings",HTTP_POST,guarded<writeDeviceSettings>,nullptr}
  };
  for (const auto &route : routes) {
    if (httpd_register_uri_handler(newServer,&route)!=ESP_OK) {
      if(nativeTls)httpd_ssl_stop(newServer);else httpd_stop(newServer);
      return;
    }
  }
  server = newServer;
  mdnsStarted=MDNS.begin(localMinerName().c_str());
  if(mdnsStarted)MDNS.addService(nativeTls?"https":"http","tcp",nativeTls?443:80);
  if(nativeTls)Serial.println("HelMiner CA SHA-256: "+localFingerprint());
  auditEvent("Info","Dashboard im Heimnetz bereit");
  Serial.printf("HelMiner: %s://%s/\n",nativeTls?"https":"http",WiFi.localIP().toString().c_str());
}
#endif
