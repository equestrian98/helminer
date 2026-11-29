#ifdef HELTEC_WIFI_LORA_32_V4
#include "heltecPrograms.h"
#include <Preferences.h>

namespace {
HeltecPrograms current;
uint32_t revision;
portMUX_TYPE programLock = portMUX_INITIALIZER_UNLOCKED;
void publish(const HeltecPrograms &p) {
  portENTER_CRITICAL(&programLock);
  current = p;
  ++revision;
  portEXIT_CRITICAL(&programLock);
}
}
HeltecPrograms heltecPrograms(uint32_t &version) {
  portENTER_CRITICAL(&programLock);
  HeltecPrograms result = current;
  version = revision;
  portEXIT_CRITICAL(&programLock);
  return result;
}
void loadHeltecPrograms() {
  Preferences prefs;
  HeltecPrograms p;
  if (!prefs.begin("v4display", true)) return;
  if (prefs.getBytesLength("programs8") == sizeof p &&
      prefs.getBytes("programs8", &p, sizeof p) == sizeof p && validPrograms(p)) {
    publish(p);
    return;
  }
  struct LegacyPrograms {
    uint8_t format, automatic, seconds, count;
    uint8_t order[11], dwell[11];
  } old{};
  if (prefs.getBytesLength("programs7") != sizeof old ||
      prefs.getBytes("programs7", &old, sizeof old) != sizeof old ||
      old.format != 1 || old.count > 11) return;
  p = HeltecPrograms{};
  p.automatic = old.automatic;
  p.seconds = old.seconds;
  p.count = old.count;
  for (unsigned i = 0; i < old.count; ++i) if (old.order[i] > 11) return;
  memcpy(p.order, old.order, sizeof old.order);
  memcpy(p.dwell, old.dwell, sizeof old.dwell);
  if (validPrograms(p)) publish(p);
}
bool saveHeltecPrograms(const HeltecPrograms &p) {
  Preferences prefs;
  if (!validPrograms(p) || !prefs.begin("v4display", false) ||
      prefs.putBytes("programs8", &p, sizeof p) != sizeof p) return false;
  publish(p);
  return true;
}
#endif
