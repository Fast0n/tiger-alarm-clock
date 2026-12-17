#pragma once
#include "Arduino.h"
enum { ESP_OK, ESP_FAIL = -1 }; static const int ESP_EFUSE_USER_DATA = 0;      // si scrive una volta sola, come nel chip
inline int esp_efuse_read_field_blob(int, void *p, int bit) { memset(p, 0, bit / 8); js_leggi("#id", (uint8_t *)p, bit / 8); return ESP_OK; }
inline int esp_efuse_write_field_blob(int, const void *p, int bit) { if (js_leggi("#id", nullptr, 0) >= 0) return ESP_FAIL; js_scrivi("#id", (const uint8_t *)p, bit / 8); return ESP_OK; }
