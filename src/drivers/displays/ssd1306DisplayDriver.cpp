
#include "displayDriver.h"

#ifdef OLED_SSD1306_128X64_DISPLAY

#include <U8g2lib.h>
#include "monitor.h"

#ifdef HELTEC_WIFI_LORA_32_V4
#include <atomic>
#include <algorithm>
#include "heltecMarket.h"
#include "heltecPools.h"
#include "heltecPrograms.h"
#include "helMinerDevice.h"
#include "helLocal.h"
#include "helMinerBootLogo.h"
#include "display.h"
#include "stratum.h"
#include "drivers/storage/storage.h"
extern TSettings Settings;
#include <Preferences.h>
#include <WiFi.h>
static std::atomic<bool> slowRefresh{true};
extern uint32_t elapsedKHs;

// Only the monitor task tracks the display schedule and the one-minute mean.
struct OledMeasurement {
  uint32_t lastDraw = 0, duration = 0;
  uint64_t kiloHashes = 0;
  float minuteRate = 0;
  uint8_t lastPage = 0;
  bool lastSlow = true, hasMinute = false;

  bool update(uint8_t page, bool slow, uint32_t now, uint32_t elapsed, uint32_t work) {
    const bool changed = !lastPage || lastSlow != slow;
    if (changed) {
      duration = 0;
      kiloHashes = 0;
      hasMinute = false;
    } else {
      duration += elapsed;
      kiloHashes += work;
      if (duration >= 60000) {
        minuteRate = 1000.0 * kiloHashes / duration;
        hasMinute = true;
        duration = 0;
        kiloHashes = 0;
      }
    }
    if (!changed && page == lastPage && slow && now - lastDraw < 5000) return false;
    lastPage = page;
    lastSlow = slow;
    lastDraw = now;
    return true;
  }
};
static OledMeasurement measurement;

static bool drawDue(uint8_t page, uint32_t elapsed) {
  if (measurement.update(page, slowRefresh.load(), millis(), elapsed, elapsedKHs)) return true;
  getCurrentHashRate(elapsed);  // Keep sampling on ticks without an OLED transfer.
  return false;
}

// The Heltec datasheet specifies an SSD1315. Software I2C keeps all
// transfers finite even when an unpowered display holds a line low.
#ifdef HELMINER_V32
static U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, SCL_PIN, SDA_PIN, U8X8_PIN_NONE);
#else
static U8G2_SSD1315_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, SCL_PIN, SDA_PIN, U8X8_PIN_NONE);
#endif
static bool oledAttempted;
static constexpr uint8_t oledAddress = 0x3C;

// U8g2's software driver writes without checking ACK. Sample the address
// ACK ourselves after reset, using open-drain outputs and a fixed clock.
static bool oledAcknowledges() {
  digitalWrite(SDA_PIN, HIGH);
  digitalWrite(SCL_PIN, HIGH);
  pinMode(SDA_PIN, OUTPUT_OPEN_DRAIN | PULLUP);
  pinMode(SCL_PIN, OUTPUT_OPEN_DRAIN | PULLUP);
  delayMicroseconds(10);
  if (!digitalRead(SDA_PIN) || !digitalRead(SCL_PIN)) return false;

  digitalWrite(SDA_PIN, LOW);  // START
  delayMicroseconds(5);
  const uint8_t writeAddress = oledAddress << 1;
  for (uint8_t mask = 0x80; mask; mask >>= 1) {
    digitalWrite(SCL_PIN, LOW);
    digitalWrite(SDA_PIN, (writeAddress & mask) ? HIGH : LOW);
    delayMicroseconds(5);
    digitalWrite(SCL_PIN, HIGH);
    delayMicroseconds(5);
  }
  digitalWrite(SCL_PIN, LOW);
  digitalWrite(SDA_PIN, HIGH);  // Release SDA for the ninth clock.
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  const bool ack = digitalRead(SCL_PIN) && !digitalRead(SDA_PIN);
  digitalWrite(SCL_PIN, LOW);
  digitalWrite(SDA_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(SCL_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SDA_PIN, HIGH);  // STOP
  return ack;
}
#else
#include <Wire.h>
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#endif
static bool oledReady;

void serialPrint_ssd1306(const mining_data &data) {
  Serial.printf(">>> Hashrate: %s KH/s | Shares: %s | Best diff: %s\n",
                data.currentHashRate.c_str(), data.completedShares.c_str(), data.bestDiff.c_str());
}

void ssd1306Display_Init(void) {
#ifdef HELTEC_WIFI_LORA_32_V4
  if (oledAttempted) return;
  oledAttempted = true;
  loadHeltecPrograms();
  Preferences prefs;
  if (prefs.begin("v4display", true)) {
    slowRefresh.store(prefs.getBool("slow", true));
    prefs.end();
  }
  Serial.printf("HelMiner OLED: powering Vext GPIO%u, reset GPIO%u\n", OLED_VEXT_PIN, OLED_RESET_PIN);
  pinMode(OLED_VEXT_PIN, OUTPUT);
  digitalWrite(OLED_VEXT_PIN, LOW);
  delay(150);
  pinMode(OLED_RESET_PIN, OUTPUT);
  digitalWrite(OLED_RESET_PIN, LOW);
  delay(20);
  digitalWrite(OLED_RESET_PIN, HIGH);
  delay(50);
  if (!oledAcknowledges()) {
    auditEvent("Fehler","OLED antwortet nicht");
    Serial.println("HelMiner OLED: no ACK at 0x3C; continuing without display");
    return;
  }
  Serial.println("HelMiner OLED: ACK at 0x3C; initializing display");
  u8g2.setI2CAddress(oledAddress << 1);
#else
  Wire.begin(SDA_PIN, SCL_PIN);
#endif
  u8g2.begin();
  oledReady = true;
#ifdef HELTEC_WIFI_LORA_32_V4
  Serial.println("HelMiner OLED: initialization finished");
#endif
}

void ssd1306Display_AlternateScreenState(void) {
#ifdef HELTEC_WIFI_LORA_32_V4
  resetToFirstScreen();
#endif
}
void ssd1306Display_AlternateRotation(void) {
#ifdef HELTEC_WIFI_LORA_32_V4
  const bool slow = !slowRefresh.load();
  slowRefresh.store(slow);
  Preferences prefs;
  if (prefs.begin("v4display", false)) {
    prefs.putBool("slow", slow);
    prefs.end();
  }
#endif
}

#ifdef HELTEC_WIFI_LORA_32_V4
static bool rotating;
static uint32_t pageSince, programRevision;
static uint8_t rotationIndex;

static HeltecPage rotatingPage(uint32_t now) {
  uint32_t revision;
  const HeltecPrograms p = heltecPrograms(revision);
  if (!rotating || revision != programRevision) {
    rotating = true;
    programRevision = revision;
    rotationIndex = 0;
    pageSince = now;
  }
  uint32_t elapsed = now - pageSince;
  if (p.automatic && elapsed >= p.interval(rotationIndex)) {
    uint32_t cycle = 0;
    for (unsigned i = 0; i < p.count; ++i) cycle += p.interval(i);
    elapsed %= cycle;
    while (elapsed >= p.interval(rotationIndex)) {
      elapsed -= p.interval(rotationIndex);
      rotationIndex = (rotationIndex + 1) % p.count;
    }
    pageSince = now - elapsed;
  }
  return static_cast<HeltecPage>(p.order[rotationIndex]);
}

// A 15-pixel Bitcoin coin, drawn directly on the monochrome OLED.
static void drawCoin() {
  u8g2.drawCircle(8, 7, 7);
  u8g2.drawVLine(5, 4, 7);
  u8g2.drawHLine(4, 4, 6);
  u8g2.drawHLine(5, 7, 5);
  u8g2.drawHLine(4, 10, 6);
  u8g2.drawVLine(10, 5, 2);
  u8g2.drawVLine(11, 8, 2);
  u8g2.drawVLine(6, 2, 2);
  u8g2.drawVLine(8, 2, 2);
  u8g2.drawVLine(6, 11, 2);
  u8g2.drawVLine(8, 11, 2);
}

static void title(const char *name) {
  drawCoin();
  u8g2.setFont(u8g2_font_7x13B_tf);
  if (u8g2.getStrWidth(name) > 108) u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(20, 12, name);
}

static void centered(const char *text, uint8_t baseline) {
  int width = u8g2.getStrWidth(text);
  u8g2.drawStr(width < 128 ? (128 - width) / 2 : 0, baseline, text);
}

static void largeValue(const char *text) {
  u8g2.setFont(u8g2_font_helvB18_tf);
  if (u8g2.getStrWidth(text) > 126) u8g2.setFont(u8g2_font_helvB12_tf);
  if (u8g2.getStrWidth(text) > 126) u8g2.setFont(u8g2_font_6x10_tf);
  centered(text, 40);
}

static void formatEuro(uint64_t cents, char (&out)[24]) {
  char digits[21];
  const int count = snprintf(digits, sizeof digits, "%llu", (unsigned long long)(cents / 100));
  unsigned pos = 0;
  for (int i = 0; i < count; ++i) {
    if (i && (count-i) % 3 == 0) out[pos++] = '.';
    out[pos++] = digits[i];
  }
  snprintf(out+pos, sizeof out-pos, ",%02u", (unsigned)(cents % 100));
}

static void footer(const char *text) {
  u8g2.setFont(u8g2_font_7x13_tf);
  if (u8g2.getStrWidth(text) > 128) u8g2.setFont(u8g2_font_6x10_tf);
  centered(text, 61);
}

static void drawClock(time_t now) {
  title("Uhrzeit");
  struct tm local{};
  if (now < 1704067200 || !localtime_r(&now, &local)) {
    largeValue("--:--");
    footer("Warte auf NTP");
    return;
  }
  char line[28];
  strftime(line, sizeof line, "%H:%M:%S", &local);
  largeValue(line);
  strftime(line, sizeof line, local.tm_isdst > 0 ? "%d.%m.%Y MESZ" : "%d.%m.%Y MEZ", &local);
  footer(line);
}

// The monitor owns the OLED. Its 100 ms animation tick watches the actual
// wall-clock second independently of mining samples and the slow refresh rate.
static bool clockVisible;
static time_t paintedSecond;
static void refreshClock(bool entering) {
  const time_t now = time(nullptr);
  if (!entering && now == paintedSecond) return;
  paintedSecond = now;
  u8g2.clearBuffer();
  drawClock(now);
  u8g2.sendBuffer();
}

static void drawPrice(time_t now) {
  title("1 BTC in EUR");
  const EuroQuote quote = heltecEuroQuote();
  if (!quote.asOf) {
    largeValue("--");
    footer("Warte auf Kurs");
    return;
  }
  char amount[24], line[28];
  formatEuro(quote.cents, amount);
  largeValue(amount);
  struct tm stamp{};
  localtime_r(&quote.asOf, &stamp);
  const bool stale = now > quote.asOf && now - quote.asOf >= 300;
  strftime(line, sizeof line, stale ? "Alt: %d.%m. %H:%M" : "Bitstamp %H:%M", &stamp);
  footer(line);
}

static void drawAddress(const char *heading, const char *text, size_t size) {
  title(heading);
  if (!size) { largeValue("--"); return; }
  // At most 80 characters in either pool field.
  const size_t cols = size <= 72 ? 18 : 20;
  u8g2.setFont(cols == 18 ? u8g2_font_7x13_tf : u8g2_font_6x10_tf);
  for (size_t off = 0; off < size; off += cols) {
    char line[21];
    const size_t n = std::min(cols, size - off);
    memcpy(line, text + off, n);
    line[n] = 0;
    u8g2.drawStr(1, 25 + (off / cols) * 12, line);
  }
}

static void drawProgram(HeltecPage page, const mining_data &data) {
  char value[32], detail[48];
  switch (page) {
    case HashPage:
      title("Hashrate / kH/s");
      largeValue(data.currentHashRate.c_str());
      if (measurement.hasMinute) snprintf(detail, sizeof detail, "60 s: %.1f kH/s", measurement.minuteRate);
      else strcpy(detail, "60 s: sammelt");
      footer(detail);
      break;
    case SharesPage: {
      uint32_t ok, rejected;
      heltecShareCounts(ok, rejected);
      title("Shares gefunden");
      snprintf(value, sizeof value, "%lu", (unsigned long)heltecSharesFound());
      largeValue(value);
      snprintf(detail, sizeof detail, "Pool OK: %lu", (unsigned long)ok);
      footer(detail);
      break;
    }
    case ClockPage: break; // Drawn by refreshClock.
    case EuroPage: drawPrice(time(nullptr)); break;
    case DifficultyPage:
      title("Beste Difficulty");
      largeValue(data.bestDiff.c_str());
      snprintf(detail, sizeof detail, "32-Bit-Shares: %s", data.completedShares.c_str());
      // Use a short label so the full 32-bit counter fits.
      if (strlen(detail) > 21) snprintf(detail, sizeof detail, "32 Bit: %s", data.completedShares.c_str());
      footer(detail);
      break;
    case JobsPage:
      title("Blockvorlagen");
      largeValue(data.templates.c_str());
      snprintf(detail, sizeof detail, "Kandidaten: %s", data.valids.c_str());
      if (strlen(detail) > 21) snprintf(detail, sizeof detail, "Kand.: %s", data.valids.c_str());
      footer(detail);
      break;
    case WorkPage:
      title("Arbeit / MHash");
      largeValue(data.totalMHashes.c_str());
      footer(data.timeMining.c_str());
      break;
    case SystemPage:
      title("Chiptemperatur");
      snprintf(value, sizeof value, "%s C", data.temp.c_str());
      largeValue(value);
      snprintf(detail, sizeof detail, "CPU %u MHz", (unsigned)getCpuFrequencyMhz());
      footer(detail);
      break;
    case NetworkPage:
      title("Heimnetz-IP");
      if (WiFi.status() == WL_CONNECTED) {
        largeValue(WiFi.localIP().toString().c_str());
        char trust[17];readTrustId(trust);
        if(*trust)snprintf(detail,sizeof detail,"CA %s",trust);
        else snprintf(detail, sizeof detail, "WLAN %ld dBm", (long)WiFi.RSSI());
        footer(detail);
      } else {
        largeValue("Offline");
        footer("Warte auf WLAN");
      }
      break;
    case PoolPage:
      snprintf(detail, sizeof detail, "Pool / %u", (unsigned)Settings.PoolPort);
      drawAddress(detail, Settings.PoolAddress.c_str(), Settings.PoolAddress.length());
      break;
    case AccountPage:
      drawAddress(heltecPools().active ? "Worker" : "Wallet / Worker", Settings.BtcWallet,
                  strnlen(Settings.BtcWallet, sizeof Settings.BtcWallet));
      break;
    case TextPage: {
      uint32_t revision;
      const HeltecPrograms p = heltecPrograms(revision);
      title("Eigener Text");
      u8g2.setFont(u8g2_font_7x13_tf);
      for (unsigned i = 0; i < 3; ++i) {
        const int width = u8g2.getUTF8Width(p.lines[i]);
        u8g2.drawUTF8((128 - width) / 2, 28 + i * 16, p.lines[i]);
      }
      break;
    }
    case PinPage:
      title("Web-PIN");
      snprintf(value, sizeof value, "%06lu", (unsigned long)heltecPoolPin());
      u8g2.setFont(u8g2_font_helvB24_tn);
      centered(value, 54);
      break;
  }
}

static void drawHeltec(HeltecPage page, unsigned long elapsed) {
  if (!oledReady) return;
  const bool enteringClock = !clockVisible && page == ClockPage;
  clockVisible = page == ClockPage;
  if (!drawDue(page, elapsed)) return;
  const mining_data data = getMiningData(elapsed);
  if (clockVisible) refreshClock(enteringClock);
  else {
    u8g2.clearBuffer();
    drawProgram(page, data);
    u8g2.sendBuffer();
  }
  serialPrint_ssd1306(data);
}

static void heltecAuto(unsigned long elapsed) { drawHeltec(rotatingPage(millis()), elapsed); }
template<HeltecPage page> static void manualPage(unsigned long elapsed) {
  rotating = false;
  drawHeltec(page, elapsed);
}
#else
void ssd1306Display_Screen1(unsigned long mElapsed) {
  if (!oledReady) return;
  mining_data data = getMiningData(mElapsed);

  u8g2.clearBuffer();

  // Header
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "NERDMINER v2");
  u8g2.drawHLine(0, 12, 128);

  // Hashrate (big)
  u8g2.setFont(u8g2_font_helvB18_tf);
  u8g2.drawStr(0, 38, data.currentHashRate.c_str());
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(90, 38, "KH/s");


  // Bottom line: shares and best diff
  u8g2.drawHLine(0, 50, 128);
  u8g2.setFont(u8g2_font_5x7_tf);
  String shares = "Shares: " + data.completedShares;
  String bestDiff = "Best: " + data.bestDiff;
  u8g2.drawStr(0, 62, shares.c_str());
  u8g2.drawStr(70, 62, bestDiff.c_str());

  u8g2.sendBuffer();
  serialPrint_ssd1306(data);
}

void ssd1306Display_Screen2(unsigned long mElapsed) {
  if (!oledReady) return;
  mining_data data = getMiningData(mElapsed);

  u8g2.clearBuffer();

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "MINING STATS");
  u8g2.drawHLine(0, 12, 128);

  u8g2.setFont(u8g2_font_5x7_tf);
  String hashrate = "Hashrate: " + data.currentHashRate + " KH/s";
  String hashes   = "Total MH: " + data.totalMHashes;
  String uptime   = "Uptime: " + data.timeMining;
  String temp     = "Temp: " + data.temp + " C";

  u8g2.drawStr(0, 26, hashrate.c_str());
  u8g2.drawStr(0, 36, hashes.c_str());
  u8g2.drawStr(0, 46, uptime.c_str());
  u8g2.drawStr(0, 55, temp.c_str());

  u8g2.sendBuffer();
  serialPrint_ssd1306(data);
}

#endif

void ssd1306Display_LoadingScreen(void) {
  Serial.println("Loading...");
  if (!oledReady) return;
  u8g2.clearBuffer();
#ifdef HELTEC_WIFI_LORA_32_V4
  const auto cfg = helMinerSettings();
  u8g2.setContrast((cfg.brightness * 255 + 50) / 100);
  u8g2.drawXBM(3, 14, 32, 32, cfg.customLogo ? cfg.logo : helMinerBootLogo);
  u8g2.setFont(u8g2_font_helvB12_tf);
  u8g2.drawStr(40,32,"HelMiner");
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(40,46,"ESP32-S3");
#else
  u8g2.setFont(u8g2_font_helvB18_tf);
  u8g2.drawStr(10, 30, "NERD");
  u8g2.drawStr(10, 55, "MINER");
#endif
  u8g2.sendBuffer();
}

void ssd1306Display_SetupScreen(void) {
  Serial.println("Setup mode...");
  if (!oledReady) return;
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(20, 20, "SETUP MODE");
  u8g2.drawStr(5, 35, "Connect to WiFi:");
  u8g2.drawStr(5, 48, "NerdMinerAP");
  u8g2.drawStr(5, 61, "MineYourCoins");
  u8g2.sendBuffer();
}

void ssd1306Display_DoLedStuff(unsigned long frame) {}
void ssd1306Display_AnimateCurrentScreen(unsigned long frame) {
#ifdef HELTEC_WIFI_LORA_32_V4
  static uint8_t applied;
  const uint8_t value = oledBrightness();
  if (oledReady && applied != value) {
    u8g2.setContrast((value * 255 + 50) / 100);
    applied = value;
  }
  if (clockVisible) refreshClock(false);
#endif
}

CyclicScreenFunction ssd1306DisplayCyclicScreens[] = {
#ifdef HELTEC_WIFI_LORA_32_V4
    heltecAuto, manualPage<PinPage>, manualPage<NetworkPage>, manualPage<PoolPage>,
    manualPage<AccountPage>, manualPage<SharesPage>, manualPage<DifficultyPage>,
    manualPage<JobsPage>, manualPage<WorkPage>, manualPage<SystemPage>
#else
    ssd1306Display_Screen1,
    ssd1306Display_Screen2
#endif
};

DisplayDriver ssd1306DisplayDriver = {
    ssd1306Display_Init,
    ssd1306Display_AlternateScreenState,
    ssd1306Display_AlternateRotation,
    ssd1306Display_LoadingScreen,
    ssd1306Display_SetupScreen,
    ssd1306DisplayCyclicScreens,
    ssd1306Display_AnimateCurrentScreen,
    ssd1306Display_DoLedStuff,
    SCREENS_ARRAY_SIZE(ssd1306DisplayCyclicScreens),
    0,
    128,
    64,
};

#endif
