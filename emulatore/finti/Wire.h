#pragma once
#include "Arduino.h"
struct WireF { std::vector<uint8_t> b; void begin(int, int, int) {} void beginTransmission(int) { b.clear(); } void write(int v) { b.push_back(v); } void write(const uint8_t *p, size_t n) { b.insert(b.end(), p, p + n); }
  int endTransmission() { js_lcd(b.data(), b.size()); return 0; } };
extern WireF Wire;
