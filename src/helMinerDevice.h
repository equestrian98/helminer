#pragma once
#include <stdint.h>
#include <ArduinoJson.h>

struct HelMinerSettings {
  uint8_t version = 1, brightness = 65, exportMode = 0, customLogo = 0;
  char host[96]{}, tlsHost[96]{};
  uint8_t logo[128]{}; // 32 x 32 pixels, least significant bit first.
};
uint32_t sampleBatteryMillivolts();
void initHelMiner();
void clearHelMiner();
HelMinerSettings helMinerSettings();
uint8_t oledBrightness();
bool saveHelMiner(const HelMinerSettings &s);
bool allowedWebOrigin(const char *origin, const char *host, const char *ip, const HelMinerSettings &settings);
void auditEvent(const char *level, const char *event); // Static strings only.
void fillAudit(JsonDocument &d);
void fillHardware(JsonDocument &d);

void loadLifetimeShares();
uint64_t lifetimeShares();

void setSwarmBrightness(uint8_t value);
