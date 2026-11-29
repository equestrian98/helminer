#ifdef HELTEC_WIFI_LORA_32_V4
#include "helMinerDevice.h"
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <atomic>
#include <esp_efuse.h>
#include <esp_chip_info.h>
#include <esp_timer.h>
#include <esp_ota_ops.h>

namespace {
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
HelMinerSettings current;
std::atomic<uint8_t> brightness{65},swarmBrightness{0};
struct Event {
  uint32_t seq, uptime, utc;
  const char *level, *message;
  uint8_t dest;
};
constexpr unsigned capacity = 32;
Event ring[capacity]{};
uint32_t sequence;
char boot[17];
bool terminated(const char *s, size_t n) { return memchr(s, 0, n) != nullptr; }
void publish(const HelMinerSettings &s) {
  portENTER_CRITICAL(&lock);
  current = s;
  portEXIT_CRITICAL(&lock);
  brightness.store(s.brightness);
}
const char *resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "Einschalten";
    case ESP_RST_EXT: return "Externer Reset";
    case ESP_RST_SW: return "Software-Neustart";
    case ESP_RST_PANIC: return "CPU-Ausnahme";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "Watchdog";
    case ESP_RST_BROWNOUT: return "Unterspannung";
    case ESP_RST_DEEPSLEEP: return "Deep-Sleep beendet";
    case ESP_RST_SDIO: return "SDIO";
    default: return "Unbekannt";
  }
}
std::atomic<uint32_t> lastBatteryMv{0};
}
uint32_t sampleBatteryMillivolts() {
#ifndef HELTEC_V4_R8
  pinMode(37, OUTPUT);
  digitalWrite(37, HIGH);
#endif
  analogSetPinAttenuation(1, ADC_6db);
  delay(10);
  analogReadMilliVolts(1);
  uint32_t sum = 0;
  for (unsigned i = 0; i < 8; ++i) sum += analogReadMilliVolts(1);
#ifndef HELTEC_V4_R8
  digitalWrite(37, LOW);
#endif
  const uint32_t measured = (sum * 49 + 40) / 80; // VBAT = Vadc * (390k + 100k) / 100k.
  lastBatteryMv.store(measured);
  return measured;
}
void initHelMiner() {
  snprintf(boot, sizeof boot, "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  Preferences prefs;
  HelMinerSettings s;
  if (prefs.begin("helminer", false) && prefs.getBytesLength("system") == sizeof s &&
      prefs.getBytes("system",&s,sizeof s) == sizeof s && s.version == 1 &&
      s.brightness >= 1 && s.brightness <= 100 && s.exportMode <= 3 && s.customLogo <= 1 &&
      terminated(s.host,sizeof s.host) && terminated(s.tlsHost,sizeof s.tlsHost)) publish(s);
  auditEvent("Info","HelMiner gestartet");
  auto cause = esp_reset_reason();
  if (cause == ESP_RST_BROWNOUT || cause == ESP_RST_PANIC || cause == ESP_RST_TASK_WDT ||
      cause == ESP_RST_WDT || cause == ESP_RST_INT_WDT) auditEvent("Fehler",resetName(cause));
}
void clearHelMiner() {
  Preferences p;
  if (p.begin("helminer",false)) p.clear();
}
HelMinerSettings helMinerSettings() {
  portENTER_CRITICAL(&lock);
  HelMinerSettings copy = current;
  portEXIT_CRITICAL(&lock);
  return copy;
}
void setSwarmBrightness(uint8_t v){swarmBrightness.store(v);}
uint8_t oledBrightness() { const auto v=swarmBrightness.load();return v?v:brightness.load(); }
bool saveHelMiner(const HelMinerSettings &s) {
  Preferences prefs;
  if (!prefs.begin("helminer",false) || prefs.putBytes("system",&s,sizeof s)!=sizeof s) return false;
  publish(s);
  return true;
}
bool allowedWebOrigin(const char *origin, const char *host, const char *ip, const HelMinerSettings &s) {
  const bool tls = !strncmp(origin,"https://",8);
  if (!tls && strncmp(origin,"http://",7)) return false;
  const char *authority = origin + (tls ? 8 : 7);
  const char *port = strchr(host, ':');
  size_t n = port ? size_t(port-host) : strlen(host);
  if (!n || n >= sizeof s.host || (port && strcmp(port,tls ? ":443" : ":80"))) return false;
  // Browsers omit the default port in Origin, even if Host includes it.
  size_t on = strlen(authority);
  if ((on != n || strncasecmp(authority,host,n)) && strcasecmp(authority,host)) return false;
  auto matches = [&](const char *name){return strlen(name)==n && !strncasecmp(name,host,n);};
  return tls ? matches(s.tlsHost) : (matches(ip) || matches(s.host));
}
void auditEvent(const char *level, const char *event) {
  const time_t utc = time(nullptr);
  Event e{0,(uint32_t)(esp_timer_get_time()/1000000),utc>=1704067200?(uint32_t)utc:0,level,event,0};
  portENTER_CRITICAL(&lock);
  e.seq = ++sequence;
  e.dest = current.exportMode;
  ring[(e.seq-1)%capacity] = e;
  portEXIT_CRITICAL(&lock);
}
void fillAudit(JsonDocument &d) {
  Event saved[capacity];
  portENTER_CRITICAL(&lock);
  uint32_t last=sequence;
  memcpy(saved,ring,sizeof saved);
  portEXIT_CRITICAL(&lock);
  d["boot"]=boot;
  d["device"]=WiFi.macAddress();
  auto rows=d.createNestedArray("events");
  const unsigned count=std::min<uint32_t>(last,capacity);
  for(unsigned i=0;i<count;++i) {
    const auto &e=saved[(last-count+i)%capacity];
    auto row=rows.createNestedObject();
    row["id"]=e.seq;row["uptime"]=e.uptime;row["utc"]=e.utc;
    row["level"]=e.level;row["event"]=e.message;row["dest"]=e.dest;
  }
}
void fillHardware(JsonDocument &d) {
  esp_chip_info_t chip; esp_chip_info(&chip);
  const uint32_t cap=(esp_efuse_read_reg(EFUSE_BLK1,4)>>3)&3;
  d["chip"]=ESP.getChipModel(); d["psramChipMiB"]=cap==1?8:cap==2?2:0;
  d["revision"]=chip.full_revision;d["cores"]=chip.cores;
  d["cpuMHz"]=getCpuFrequencyMhz();d["xtalMHz"]=getXtalFrequencyMhz();d["sdk"]=esp_get_idf_version();
#if defined(HELMINER_V32)
  d["profile"]="V3.2 FN8";
#elif defined(HELTEC_V4_R8)
  d["profile"]="V4 R8";
#else
  d["profile"]="V4 R2";
#endif
  d["heapTotal"]=ESP.getHeapSize();d["heapFree"]=ESP.getFreeHeap();d["heapMin"]=ESP.getMinFreeHeap();
  d["maxAlloc"]=ESP.getMaxAllocHeap();d["psramUsable"]=ESP.getPsramSize();d["psramFree"]=ESP.getFreePsram();
  d["flash"]=ESP.getFlashChipSize();d["flashMHz"]=ESP.getFlashChipSpeed()/1000000;
  d["appBytes"]=ESP.getSketchSize();
  const auto part=esp_ota_get_running_partition(); if(part){d["partition"]=part->label;d["appCapacity"]=part->size;}
  d["reset"]=resetName(esp_reset_reason());d["uptime"]=esp_timer_get_time()/1000000;
  d["temp"]=temperatureRead(); d["vbatMv"]=lastBatteryMv.load();
  d["mac"]=WiFi.macAddress();d["ssid"]=WiFi.SSID();d["rssi"]=WiFi.RSSI();d["channel"]=WiFi.channel();
  d["ip"]=WiFi.localIP().toString();d["gateway"]=WiFi.gatewayIP().toString();
  d["dns"]=WiFi.dnsIP().toString();d["netmask"]=WiFi.subnetMask().toString();
}
#endif
