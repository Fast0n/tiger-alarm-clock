#pragma once
#include "WiFi.h"
#include "NetworkClientSecure.h"
struct HTTPClient { void setConnectTimeout(int) {} void setTimeout(int) {} bool begin(NetworkClientSecure &, const String &u) { url = u; rx = ""; return true; } String url, rx; void addHeader(const char *, const char *) {}
  int POST(const String &b) { if (WiFi.status() != WL_CONNECTED) return -1; int c = js_http(url.c_str(), b.c_str()); if (c == 200) { rx.resize(js_httpcorpo(nullptr)); js_httpcorpo((uint8_t *)rx.data()); } return c; }
  int GET() { return WiFi.status() == WL_CONNECTED ? 200 : -1; }
  String getString() { if (!rx.isEmpty()) return rx; char b[120]; snprintf(b, sizeof b, "{\"current\":{\"temperature_2m\":%.1f,\"weather_code\":%d}}", js_val(5), (int)js_val(6)); return b; } void end() {} };
