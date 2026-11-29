#pragma once
#include <stdint.h>
#include <time.h>

struct EuroQuote {
  uint64_t cents = 0;
  time_t asOf = 0;
};

void startHeltecClockAndPrice();
EuroQuote heltecEuroQuote();
