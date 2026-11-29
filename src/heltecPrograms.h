#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

enum HeltecPage : uint8_t {
  HashPage = 1, SharesPage, ClockPage, EuroPage, DifficultyPage, JobsPage,
  WorkPage, SystemPage, NetworkPage, PoolPage, AccountPage, TextPage, PinPage
};
constexpr unsigned programCount = TextPage;
struct HeltecPrograms {
  uint8_t format = 2, automatic = 1, seconds = 8, count = 4;
  uint8_t order[programCount] = {HashPage, SharesPage, ClockPage, EuroPage};
  uint8_t dwell[programCount] = {}; // Zero uses the common duration.
  char lines[3][37] = {"Mein NerdMiner", "", ""};
  uint32_t interval(unsigned slot) const {
    const unsigned overrideSeconds = dwell[order[slot] - 1];
    return 1000u * (overrideSeconds ? overrideSeconds : seconds);
  }
};
// Each line fits 18 glyphs in the 7x13 Latin-1 font.
inline bool validTextLine(const char *text, size_t bytes) {
  unsigned glyphs = 0;
  for (size_t i = 0; i < bytes; ++i) {
    const unsigned char c = text[i];
    if (++glyphs > 18) return false;
    if (c >= 32 && c <= 126) continue;
    if ((c != 0xc2 && c != 0xc3) || ++i == bytes) return false;
    const unsigned char tail = text[i];
    if (tail < (c == 0xc2 ? 0xa0 : 0x80) || tail > 0xbf) return false;
  }
  return true;
}
inline bool validPrograms(const HeltecPrograms &p) {
  if (p.format != 2 || p.automatic > 1 || p.seconds < 2 || p.seconds > 120 ||
      !p.count || p.count > programCount) return false;
  for (uint8_t s : p.dwell) if (s == 1 || s > 120) return false;
  for (const auto &line : p.lines) {
    const size_t n = strnlen(line, sizeof line);
    if (n == sizeof line || !validTextLine(line, n)) return false;
  }
  unsigned seen = 0;
  for (unsigned i = 0; i < p.count; ++i) {
    const unsigned id = p.order[i];
    if (id < 1 || id > programCount || (seen & (1u << id))) return false;
    seen |= 1u << id;
  }
  return true;
}
void loadHeltecPrograms();
HeltecPrograms heltecPrograms(uint32_t &revision);
bool saveHeltecPrograms(const HeltecPrograms &p);
