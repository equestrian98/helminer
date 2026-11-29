#ifdef HELTEC_WIFI_LORA_32_V4
#include "heltecPools.h"
#include "drivers/storage/storage.h"
#include <Preferences.h>
#include <atomic>
#include <esp_system.h>
extern TSettings Settings;

namespace {
HeltecPools pools;
uint32_t editPin;
std::atomic<bool> restart{false};
}

void loadHeltecPools() {
  Preferences prefs;
  HeltecPool &legacy = pools.profiles[0];
  strlcpy(legacy.host, Settings.PoolAddress.c_str(), sizeof legacy.host);
  snprintf(legacy.user,sizeof legacy.user,"%.*s",(int)sizeof(Settings.BtcWallet)-1,Settings.BtcWallet);
  snprintf(legacy.password,sizeof legacy.password,"%.*s",(int)sizeof(Settings.PoolPassword)-1,Settings.PoolPassword);
  legacy.port = Settings.PoolPort;
  if (prefs.begin("v4pools", true)) {
    HeltecPools saved;
    if (prefs.getBytesLength("profiles") == sizeof saved &&
        prefs.getBytes("profiles",&saved,sizeof saved) == sizeof saved && saved.format == 1 && saved.active < 2) {
      bool valid = true;
      for (const auto &p : saved.profiles)
        valid = valid && memchr(p.host,0,sizeof p.host) && memchr(p.user,0,sizeof p.user) &&
                memchr(p.password,0,sizeof p.password);
      if (valid && saved.profiles[saved.active].host[0] && saved.profiles[saved.active].port) pools = saved;
    }
    prefs.end();
  }
  const HeltecPool &p = pools.profiles[pools.active];
  Settings.PoolAddress = p.host;
  Settings.PoolPort = p.port;
  strlcpy(Settings.BtcWallet,p.user,sizeof Settings.BtcWallet);
  strlcpy(Settings.PoolPassword,p.password,sizeof Settings.PoolPassword);
  editPin = 100000 + esp_random() % 900000;
}

const HeltecPools &heltecPools() { return pools; }
uint32_t heltecPoolPin() { return editPin; }
bool saveHeltecPools(const HeltecPools &next) {
  Preferences prefs;
  if (!prefs.begin("v4pools", false)) return false;
  const bool ok = prefs.putBytes("profiles",&next,sizeof next) == sizeof next;
  prefs.end();
  return ok;
}
void clearHeltecPools() {
  Preferences prefs;
  if (prefs.begin("v4pools", false)) { prefs.remove("profiles"); prefs.end(); }
}
void schedulePoolRestart() { restart.store(true); }
void checkPoolRestart() {
  if (restart.load()) { delay(900); ESP.restart(); }
}
#endif
