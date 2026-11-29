#pragma once

// Heltec WiFi LoRa 32 V4, ESP32-S3R2 and ESP32-S3R8 variants with integrated OLED.
#define OLED_SSD1306_128X64_DISPLAY
#define SDA_PIN 17
#define SCL_PIN 18
#define OLED_RESET_PIN 21
#if defined(HELTEC_V4_R8)
#define OLED_VEXT_PIN 40
#else
#define OLED_VEXT_PIN 36
#endif
#define PIN_BUTTON_1 0
