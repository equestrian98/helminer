#pragma once
#include <stdint.h>

struct HeltecPool {
  char host[81]{};
  char user[80]{};
  char password[80]{};
  uint16_t port = 3333;
};

struct HeltecPools {
  uint32_t format = 1;
  uint8_t active = 0;
  HeltecPool profiles[2];
};

void loadHeltecPools();
void clearHeltecPools();
const HeltecPools &heltecPools();
bool saveHeltecPools(const HeltecPools &next);
uint32_t heltecPoolPin();
void schedulePoolRestart();
void checkPoolRestart();
