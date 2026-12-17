#pragma once
#include "Arduino.h"
enum { WIFI_OFF, WIFI_STA, WIFI_AP, WIFI_AP_STA, WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
struct IPAddress { const char *s; String toString() const { return String(s); } };
struct WiFiF { int m = 0; bool chiesto = false; uint32_t da = 0;
  void mode(int x) { m = x; if (!(x & 1)) chiesto = false; } void begin(const char *, const char *) { chiesto = true; da = millis(); } void setAutoReconnect(bool) {} void disconnect(bool) { chiesto = false; }
  int status() { return m & 1 && chiesto && js_val(3) > 0 && millis() - da > 1500 ? WL_CONNECTED : WL_DISCONNECTED; }
  int waitForConnectResult(int) { da -= 2000; return status(); }
  void softAP(const char *, const char *) {} void softAPdisconnect(bool) {} IPAddress softAPIP() { return {"192.168.4.1"}; } IPAddress localIP() { return {"192.168.1.50"}; } };
extern WiFiF WiFi;
