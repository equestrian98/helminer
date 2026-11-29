#ifdef HELTEC_WIFI_LORA_32_V4
#include "heltecMarket.h"
#include "helMinerDevice.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_http_client.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Arduino 2.x shadows the IDF header with an Arduino-specific bundle.
// esp_http_client uses the full trust store from the linked IDF SDK.
extern "C" esp_err_t esp_crt_bundle_attach(void *config);

namespace {
EuroQuote quote;
portMUX_TYPE quoteLock = portMUX_INITIALIZER_UNLOCKED;
constexpr time_t earliestClock = 1704067200; // 2024-01-01 UTC
constexpr char berlinTimezone[] = "CET-1CEST,M3.5.0/2,M10.5.0/3";

bool parseTicker(char *buffer, size_t count, time_t now, EuroQuote &result) {
  StaticJsonDocument<384> json;
  StaticJsonDocument<96> filter;
  filter["last"] = true;
  filter["timestamp"] = true;
  if (deserializeJson(json, buffer, count, DeserializationOption::Filter(filter))) return false;
  const char *last = json["last"];
  const char *stamp = json["timestamp"];
  if (!last || !*last || !stamp || !*stamp) return false;
  char *end;
  const double price = strtod(last, &end);
  if (*end || !isfinite(price) || price < 0.005 || price > 9999999999.0) return false;
  const long long when = strtoll(stamp, &end, 10);
  if (*end || when < earliestClock || when > (int64_t)now + 60 || when > INT32_MAX) return false;
  result.cents = (uint64_t)llround(price * 100.0);
  result.asOf = (time_t)when;
  return true;
}

struct TickerBody {
  char bytes[1536];
  size_t used = 0;
  bool overflow = false;
};

esp_err_t collectTicker(esp_http_client_event_t *event) {
  if (event->event_id != HTTP_EVENT_ON_DATA || event->data_len <= 0) return ESP_OK;
  TickerBody &body = *static_cast<TickerBody *>(event->user_data);
  const size_t count = (size_t)event->data_len;
  if (body.overflow || count > sizeof(body.bytes) - body.used) {
    body.overflow = true;
    return ESP_FAIL;
  }
  memcpy(body.bytes + body.used, event->data, count);
  body.used += count;
  return ESP_OK;
}

bool fetchQuote() {
  TickerBody body;
  esp_http_client_config_t cfg{};
  cfg.url = "https://www.bitstamp.net/api/v2/ticker/btceur/";
  cfg.user_agent = "NerdMiner-HeltecV4/5";
  cfg.timeout_ms = 5000;
  cfg.disable_auto_redirect = true;
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.event_handler = collectTicker;
  cfg.user_data = &body;
  const auto client = esp_http_client_init(&cfg);
  if (!client) return false;
  const bool ok = esp_http_client_perform(client) == ESP_OK &&
      esp_http_client_get_status_code(client) == 200 &&
      esp_http_client_is_complete_data_received(client) && !body.overflow;
  esp_http_client_cleanup(client);
  EuroQuote next;
  if (!ok || !parseTicker(body.bytes, body.used, time(nullptr), next)) return false;
  portENTER_CRITICAL(&quoteLock);
  if (next.asOf >= quote.asOf) quote = next;
  portEXIT_CRITICAL(&quoteLock);
  return true;
}

void priceTask(void *) {
  for (;;) {
    if (WiFi.status() != WL_CONNECTED || time(nullptr) < earliestClock) {
      vTaskDelay(pdMS_TO_TICKS(3000));
      continue;
    }
    static bool failed;
    const bool ok=fetchQuote();
    if (!ok && !failed) auditEvent("Warnung","BTC-Kurs nicht abrufbar");
    failed=!ok;
    vTaskDelay(pdMS_TO_TICKS(60000));
  }
}
} // namespace

void startHeltecClockAndPrice() {
  configTzTime(berlinTimezone, "de.pool.ntp.org", "time.cloudflare.com", "pool.ntp.org");
  // A network timeout must never hold the monitor, buttons or mining tasks.
  if (xTaskCreate(priceTask, "BTC-EUR", 8192, nullptr, 2, nullptr) != pdPASS)
    Serial.println("Heltec: BTC/EUR task could not start");
}

EuroQuote heltecEuroQuote() {
  portENTER_CRITICAL(&quoteLock);
  const EuroQuote copy = quote;
  portEXIT_CRITICAL(&quoteLock);
  return copy;
}
#endif
