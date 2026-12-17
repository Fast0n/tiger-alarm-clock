// Hardware finto per far girare il firmware nel browser. Il firmware si compila senza modifiche.
#pragma once
#include <emscripten.h>
#include <string>
#include <functional>
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <cstdlib>
#include <sys/time.h>
using std::min; using std::max; using std::isnan;
#define PROGMEM
#define RTC_DATA_ATTR __attribute__((section("rtc")))
#define BIT(n) (1UL << (n))
#define constrain(v, a, b) ((v) < (a) ? (a) : (v) > (b) ? (b) : (v))
enum { LOW, HIGH, INPUT = 1, OUTPUT = 3, INPUT_PULLUP = 5 };

// orologio della scheda = ora del mondo + scarto, tenuto dalla pagina
extern "C" { double js_ora(); double js_ms(); void js_regola(double); double js_val(int); void js_pin(int, int); void js_log(const char *); void js_lcd(const uint8_t *, int); void js_fine(double, int);
  int js_leggi(const char *, uint8_t *, int); void js_scrivi(const char *, const uint8_t *, int); void js_risposta(int, const char *, const char *); int js_http(const char *, const char *); int js_httpcorpo(uint8_t *); double js_mondo(); }
inline time_t emu_time(time_t *t) { time_t v = (time_t)js_ora(); if (t) *t = v; return v; }
inline int emu_settod(const struct timeval *v, const void *) { js_regola((double)v->tv_sec); return 0; }
#define time(x) emu_time(x)
#define settimeofday(a, b) emu_settod(a, b)
inline uint32_t millis() { return (uint32_t)js_ms(); }
inline void delay(uint32_t) {}
inline void delayMicroseconds(uint32_t) {}
inline uint32_t esp_random() { return (uint32_t)(emscripten_random() * 4294967295.0); }

class String : public std::string {
public:
  using std::string::string;
  String() {} String(const std::string &s) : std::string(s) {} String(const char *c) : std::string(c ? c : "") {}
  explicit String(float v, int d) { char b[32]; snprintf(b, sizeof b, "%.*f", d, v); assign(b); }
private: using const_iterator = std::string::const_iterator;   // ArduinoJson deve vederla come String, non come contenitore
public:
  bool isEmpty() const { return empty(); }
  String substring(int a, int b) const { return String(substr(a, b - a)); }
  String operator+(const String &o) const { return String((const std::string &)*this + (const std::string &)o); }
  String operator+(const char *o) const { return String((const std::string &)*this + o); }
  bool startsWith(const char *s) const { return rfind(s, 0) == 0; } bool endsWith(const char *s) const { size_t n = strlen(s); return size() >= n && !compare(size() - n, n, s); } void remove(size_t i) { erase(i); }
  bool concat(const char *s) { append(s); return true; } bool concat(const char *s, size_t n) { append(s, n); return true; } bool concat(char c) { push_back(c); return true; }
  bool reserve(size_t n) { std::string::reserve(n); return true; }
};
inline String operator+(const char *a, const String &b) { return String(a) + b; }

// valori letti dalla pagina: 0 usb, 1 mV pile, 2 gradi stanza, 3 rete presente, 4 tasti premuti (bit 0-3 sotto, 4 sopra, 5 tocco), 5 gradi fuori, 6 codice meteo, 7 causa risveglio
extern uint8_t modo[49], livello[49];
static const uint8_t FILI[4] = {11, 12, 13, 14}, TASTO[4] = {0b0101, 0b1001, 0b0110, 0b1010};
inline int leggiPin(int p, int tasti) {
  if (p == 18) return js_val(0) > 0;
  if (modo[p] == OUTPUT) return livello[p];
  for (int k = 0; k < 4; k++) if (tasti >> k & 1) for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++)
    if (a != b && FILI[a] == p && TASTO[k] >> a & 1 && TASTO[k] >> b & 1 && modo[FILI[b]] == OUTPUT && !livello[FILI[b]]) return 0;
  if (p == 2 && tasti & 16 && modo[1] == OUTPUT && !livello[1]) return 0;
  if (p == 21 && tasti & 32) return 0;
  return 1;
}
inline void pinMode(int p, int m) { modo[p] = m; }
inline void digitalWrite(int p, int v) { livello[p] = v; if (p == 4) js_pin(p, v); }
inline int digitalRead(int p) { return leggiPin(p, (int)js_val(4)); }
inline int analogReadMilliVolts(int p) {
  if (p == 8) return (int)js_val(1) / 2;
  if (p == 7 && livello[6]) { float r = 10000 * expf(3950 * (1 / ((float)js_val(2) + 273.15f) - 1 / 298.15f)); return (int)(3300 * r / (r + 10000)); }
  return 0;
}
inline bool ledcAttach(int, int, int) { return true; }
inline void ledcWrite(int p, int v) { js_pin(p, v); }
inline void ledcWriteTone(int p, int hz) { js_pin(p, hz); }

#define xTaskCreate(f, nome, pila, arg, pri, h) (f(arg), 1)   // qui il lavoro in parallelo si fa subito
#define pdPASS 1
#define vTaskDelete(x) (void)0
struct SerialF { void begin(int) {} void flush() {} void println(const char *s) { js_log(s); }
  void printf(const char *f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); js_log(b); } };
extern SerialF Serial;
struct EspF { uint64_t getEfuseMac() { return 0xA1B200000000ULL; } void restart() { js_fine(-1, 0); } };
extern EspF ESP;

typedef int gpio_num_t;
inline void gpio_hold_en(int) {} inline void gpio_hold_dis(int) {} inline void rtc_gpio_deinit(int) {} inline void rtc_gpio_pullup_en(int) {} inline void rtc_gpio_pulldown_dis(int) {}
enum { ESP_EXT1_WAKEUP_ANY_LOW, ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON, ESP_SLEEP_WAKEUP_TIMER = 4 };
extern uint64_t emu_maschera; extern double emu_sec;
inline void esp_sleep_enable_ext1_wakeup(uint64_t m, int) { emu_maschera = m; }
inline void esp_sleep_enable_ext0_wakeup(int, int) {}
inline void esp_sleep_pd_config(int, int) {}
inline void esp_sleep_enable_timer_wakeup(uint64_t us) { emu_sec = us / 1e6; }
inline uint32_t esp_sleep_get_wakeup_causes() { return js_val(7) == 1 ? BIT(ESP_SLEEP_WAKEUP_TIMER) : 0; }
inline void esp_deep_sleep_start() {                 // quali tasti sveglierebbero davvero la scheda
  int chi = 0; for (int k = 0; k < 6; k++) for (int p = 0; p < 49; p++) if (emu_maschera >> p & 1 && !leggiPin(p, 1 << k)) chi |= 1 << k;
  js_fine(emu_sec, chi);
}
