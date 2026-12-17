#include "Arduino.h"
#include "Wire.h"
#include "WiFi.h"
#include "ESPmDNS.h"
#include "Update.h"
#include "esp_sntp.h"
uint8_t modo[49], livello[49]; SerialF Serial; EspF ESP; WireF Wire; WiFiF WiFi; MdnsF MDNS; UpdF Update; uint64_t emu_maschera; double emu_sec; bool emu_ntp, emu_fatto;
extern const uint8_t ca_a[] asm("_binary_x509_crt_bundle_start"); const uint8_t ca_a[1] = {0};
extern const uint8_t ca_b[] asm("_binary_x509_crt_bundle_end"); const uint8_t ca_b[1] = {0};
#include "../firmware/src/main.cpp"
extern uint8_t rtc_a[] asm("__start_rtc"), rtc_b[] asm("__stop_rtc");
extern "C" {
EMSCRIPTEN_KEEPALIVE uint8_t *emu_rtc() { return rtc_a; }
EMSCRIPTEN_KEEPALIVE int emu_rtcn() { return rtc_b - rtc_a; }
EMSCRIPTEN_KEEPALIVE void emu_setup() { setup(); }
EMSCRIPTEN_KEEPALIVE void emu_loop() { loop(); }
EMSCRIPTEN_KEEPALIVE double emu_prossima() { return (double)prossima; }
EMSCRIPTEN_KEEPALIVE void emu_http(int m, const char *u, const char *b, const char *t) { web.richiesta(m, u, b, t); }
}
