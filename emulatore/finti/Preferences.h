#pragma once
#include "Arduino.h"
struct Preferences {
  bool begin(const char *) { return true; }
  size_t getBytesLength(const char *k) { int n = js_leggi(k, nullptr, 0); return n < 0 ? 0 : n; }
  size_t getBytes(const char *k, void *p, size_t n) { int l = js_leggi(k, nullptr, 0); if (l < 0 || (size_t)l > n) return 0; js_leggi(k, (uint8_t *)p, l); return l; }
  size_t putBytes(const char *k, const void *p, size_t n) { js_scrivi(k, (const uint8_t *)p, n); return n; }
  template <class T> T val(const char *k, T d) { T v; return getBytes(k, &v, sizeof v) == sizeof v ? v : d; }
  bool getBool(const char *k, bool d) { return val<uint8_t>(k, d); } uint32_t getUInt(const char *k, uint32_t d) { return val(k, d); } void putUInt(const char *k, uint32_t v) { putBytes(k, &v, 4); } uint8_t getUChar(const char *k, uint8_t d) { return val(k, d); } float getFloat(const char *k, float d) { return val(k, d); }
  String getString(const char *k, const String &d) { int n = js_leggi(k, nullptr, 0); if (n < 0) return d; std::string s(n, 0); js_leggi(k, (uint8_t *)s.data(), n); return String(s); }
  void putBool(const char *k, bool v) { uint8_t b = v; putBytes(k, &b, 1); } void putUChar(const char *k, uint8_t v) { putBytes(k, &v, 1); } void putFloat(const char *k, float v) { putBytes(k, &v, 4); }
  void putString(const char *k, const String &v) { putBytes(k, v.data(), v.size()); }
};
