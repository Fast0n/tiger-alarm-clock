// TigerClock v0.1 - Fast0n
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <ArduinoJson.h>
#include <esp_sntp.h>
#include <driver/rtc_io.h>
#include <sys/time.h>
#include "lcd.h"
#include "tasti.h"
#include "pagina.h"

extern const uint8_t ca_inizio[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t ca_fine[] asm("_binary_x509_crt_bundle_end");

struct Config {
  bool h24 = true, celsius = true, ruota = true;      // ruota = dP-1 (ora, data, temperatura, meteo)
  Sveglia sv[2] = {{7, 0, 0}, {8, 0, 0}};
  uint8_t luce = 200;                                  // 0-255
  float corr = 0;                                      // correzione sensore in gradi
  String ssid, pass, citta = "Roma", tz = "CET-1CEST,M3.5.0,M10.5.0/3", token, cloud = CLOUD_URL;
  float lat = 41.89f, lon = 12.48f;
} cfg;

// Sopravvivono al sonno profondo
RTC_DATA_ATTR time_t ultimoSync = 0, ultimoTentativo = 0, rinvio = 0;
RTC_DATA_ATTR uint8_t suonata = 0;                     // quale sveglia suona o e' rimandata: la sua icona lampeggia
RTC_DATA_ATTR float meteoT = 0;
RTC_DATA_ATTR int16_t meteoC = -1;
RTC_DATA_ATTR time_t meteoQ = 0;

enum Stato : uint8_t { NORMALE, REG_ORA, VEDI_SV, REG_SV, SUONA, CALIBRA, IMPARA } stato = NORMALE;
uint8_t passo = 0, quale = 0;
uint32_t tStato = 0, attivoFino = 0, tFaccia = 0;
Faccia faccia = F_SPIRALE;
time_t prossima = 0;
String testo; uint32_t tTesto = 0;
float tempStanza = NAN;
struct tm reg;

Preferences pref; Lcd lcd; Schermo s; WebServer web(80); DNSServer dns;
bool punto = false, serverOn = false;
String pin; uint32_t pinFino = 0, bloccoFino = 0; uint8_t errori = 0;

bool usb() { return digitalRead(PIN_USB); }
bool oraValida() { return time(nullptr) > 1700000000; }
void sveglio(uint32_t ms = SVEGLIO_PILE_MS) { uint32_t f = millis() + ms; if ((int32_t)(f - attivoFino) > 0) attivoFino = f; }
void messaggio(const String &t) { testo = t.substring(0, 120); tTesto = millis(); sveglio(testo.length() * 4 * 70 + 3000); }

// ---------- impostazioni
void salva() {
  pref.putBool("h24", cfg.h24); pref.putBool("cel", cfg.celsius); pref.putBool("ruota", cfg.ruota); pref.putBytes("sv", cfg.sv, sizeof cfg.sv);
  pref.putUChar("luce", cfg.luce); pref.putFloat("corr", cfg.corr); pref.putString("ssid", cfg.ssid); pref.putString("pass", cfg.pass);
  pref.putString("citta", cfg.citta); pref.putString("tz", cfg.tz); pref.putFloat("lat", cfg.lat); pref.putFloat("lon", cfg.lon);
}
void carica() {
  cfg.h24 = pref.getBool("h24", cfg.h24); cfg.celsius = pref.getBool("cel", cfg.celsius); cfg.ruota = pref.getBool("ruota", cfg.ruota);
  if (pref.getBytesLength("sv") == sizeof cfg.sv) pref.getBytes("sv", cfg.sv, sizeof cfg.sv);
  cfg.luce = pref.getUChar("luce", cfg.luce); cfg.corr = pref.getFloat("corr", 0);
  cfg.ssid = pref.getString("ssid", ""); cfg.pass = pref.getString("pass", "");
  cfg.citta = pref.getString("citta", cfg.citta); cfg.tz = pref.getString("tz", cfg.tz);
  cfg.lat = pref.getFloat("lat", cfg.lat); cfg.lon = pref.getFloat("lon", cfg.lon);
  cfg.token = pref.getString("token", ""); cfg.cloud = pref.getString("cloud", cfg.cloud);
  if (cfg.token.length() != 32) { char t[33]; for (int i = 0; i < 4; i++) snprintf(t + i * 8, 9, "%08lx", (unsigned long)esp_random()); cfg.token = t; pref.putString("token", cfg.token); }
}
void ricalcola() {
  time_t ora = time(nullptr); if (!oraValida()) { prossima = 0; return; }
  if (prossima && ora >= prossima && ora - prossima < 120) return;       // scattata ma non ancora servita da loop()
  prossima = prossimaSveglia(ora, cfg.sv, 2);
  if (rinvio > ora && (!prossima || rinvio < prossima)) prossima = rinvio;
}

// ---------- sensori, luce, buzzer
void leggiTemp() {
  digitalWrite(PIN_NTC_P, HIGH); delay(3);
  float v = analogReadMilliVolts(PIN_NTC); digitalWrite(PIN_NTC_P, LOW);
  if (v < 100 || v > 3100) { tempStanza = NAN; return; }            // sensore assente o in corto
  float r = 10000 * v / (3300 - v);
  tempStanza = 1 / (1 / 298.15f + log(r / 10000) / 3950) - 273.15f + cfg.corr;
}
int pileMv() { return analogReadMilliVolts(PIN_BATT) * 2; }
void luce(uint8_t v) { static int p = -1; if (p != v) { p = v; ledcWrite(PIN_LUCE, v); } }
void suono(int hz) { static int p = -1; if (p != hz) { p = hz; ledcWriteTone(PIN_BUZZER, hz); } }

// ---------- rete
bool meteoAggiorna() {
  NetworkClientSecure c; c.setCACertBundle(ca_inizio, ca_fine - ca_inizio);
  HTTPClient h; h.setConnectTimeout(5000); h.setTimeout(5000);
  String u = "https://api.open-meteo.com/v1/forecast?current=temperature_2m,weather_code&latitude=" + String(cfg.lat, 4) + "&longitude=" + String(cfg.lon, 4);
  if (!h.begin(c, u)) return false;
  bool ok = false;
  if (h.GET() == 200) {
    JsonDocument d;
    if (!deserializeJson(d, h.getString()) && d["current"]["temperature_2m"].is<float>()) {
      meteoT = d["current"]["temperature_2m"]; meteoC = d["current"]["weather_code"] | 3; meteoQ = time(nullptr); ok = true;
    }
  }
  h.end(); return ok;
}
void avviaNtp() { configTzTime(cfg.tz.c_str(), "pool.ntp.org", "time.cloudflare.com"); }

uint8_t coppie[4] = {0b0101, 0b1001, 0b0110, 0b1010};         // TIME, ALARM, UP, DOWN: ipotesi matrice 2x2, finche' non si abbinano
#include "cloud.h"

// A pile: collegati, aggiorna, spegni. Blocca al massimo una ventina di secondi.
void syncPile() {
  ultimoTentativo = max<time_t>(1, time(nullptr));      // 0 = mai provato da quando ha corrente
  if (cfg.ssid.isEmpty()) return;
  WiFi.mode(WIFI_STA); WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  if (WiFi.waitForConnectResult(8000) == WL_CONNECTED) {
    sntp_set_sync_status(SNTP_SYNC_STATUS_RESET); avviaNtp();
    for (int i = 0; i < 50 && sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED; i++) delay(100);
    if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) ultimoSync = ultimoTentativo = time(nullptr);
    meteoAggiorna();
    if (cloudPrepara()) { cloudInvia(); cloudRicevi(); }
  }
  WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
}

// ---------- web
bool autorizzato() {
  if (!lcd.calibrati() || web.header("X-Token") == cfg.token) return true;   // prima della calibrazione il PIN non si potrebbe leggere
  web.send(401, "application/json", "{\"errore\":\"accesso\"}"); return false;
}
void ok() { web.send(200, "application/json", "{\"ok\":true}"); }
void errore(const char *t) { JsonDocument d; d["errore"] = t; String o; serializeJson(d, o); web.send(400, "application/json", o); }
bool corpo(JsonDocument &d) { if (!deserializeJson(d, web.arg("plain"))) return true; errore("Dati non validi"); return false; }

void apiStato() {
  if (!autorizzato()) return;
  JsonDocument d; d["versione"] = VERSIONE; d["ora"] = (long)time(nullptr); d["oraValida"] = oraValida(); d["h24"] = cfg.h24; d["celsius"] = cfg.celsius; d["ruota"] = cfg.ruota;
  d["luce"] = cfg.luce; d["corr"] = cfg.corr; d["ssid"] = cfg.ssid; d["citta"] = cfg.citta; d["tz"] = cfg.tz; d["lat"] = cfg.lat; d["lon"] = cfg.lon;
  for (auto &x : cfg.sv) { JsonObject o = d["sveglie"].add<JsonObject>(); o["h"] = x.h; o["m"] = x.m; o["attiva"] = (bool)x.attiva; }
  if (!isnan(tempStanza)) d["stanza"] = tempStanza;
  if (meteoC >= 0) { d["meteo"]["t"] = meteoT; d["meteo"]["nome"] = nomeMeteo(daWmo(meteoC)); }
  d["pile"] = pileMv(); d["lcd"] = lcd.ok; d["calibrati"] = lcd.calibrati(); d["collegato"] = WiFi.status() == WL_CONNECTED;
  d["cloud"] = cfg.cloud; d["seriale"] = seriale; d["associato"] = associato; if ((int32_t)(associaFino - millis()) > 0) d["codice"] = codice;
  String o; serializeJson(d, o); web.send(200, "application/json", o);
}
void apiConfig() {
  if (!autorizzato()) return; JsonDocument d; if (!corpo(d)) return;
  String u = d["cloud"] | cfg.cloud.c_str(); while (u.endsWith("/")) u.remove(u.length() - 1);
  if (!u.isEmpty() && (!u.startsWith("https://") || u.length() > 100)) return errore("L'indirizzo del cloud deve iniziare con https://");
  if (const char *e = applica(d)) return errore(e);
  if (u != cfg.cloud) { cfg.cloud = u; associato = false; cloudUltimo = 0; pref.putString("cloud", u); pref.putUInt("rev", 0); pref.putString("snap", ""); }
  ok();
}
void apiAssocia() { if (!autorizzato()) return; cloudAssocia(); ok(); }
void apiWifi() {
  if (!autorizzato()) return; JsonDocument d; if (!corpo(d)) return;
  String n = d["ssid"] | "", p = d["pass"] | ""; if (n.isEmpty() || n.length() > 32 || p.length() > 63) return errore("Nome o password della rete non validi");
  cfg.ssid = n; cfg.pass = p; salva(); ok(); delay(500); ESP.restart();
}
void apiPin() {
  if ((int32_t)(bloccoFino - millis()) > 0) return errore("Troppi tentativi, riprova tra 5 minuti");
  char t[5]; snprintf(t, sizeof t, "%04u", (unsigned)(esp_random() % 10000)); pin = t; pinFino = millis() + 60000; ok();
}
void apiLogin() {
  JsonDocument d; if (!corpo(d)) return;
  if ((int32_t)(bloccoFino - millis()) > 0) return errore("Troppi tentativi, riprova tra 5 minuti");
  if (pin.isEmpty() || (int32_t)(pinFino - millis()) <= 0) return errore("PIN scaduto: chiedine uno nuovo");
  if (pin != (d["pin"] | "")) { if (++errori >= 5) { errori = 0; pin = ""; bloccoFino = millis() + 300000; } return errore("PIN errato"); }
  pin = ""; errori = 0; JsonDocument r; r["token"] = cfg.token; String o; serializeJson(r, o); web.send(200, "application/json", o);
}
void apiMessaggio() { if (!autorizzato()) return; JsonDocument d; if (!corpo(d)) return; messaggio(d["testo"] | ""); ok(); }
void apiCalibra() {                       // {contatto} | {ind,bit} | {fine:true}
  if (!autorizzato()) return; JsonDocument d; if (!corpo(d)) return;
  if (d["fine"] | false) { stato = NORMALE; return ok(); }
  int c = d["contatto"] | -1, i = d["ind"] | -1, b = d["bit"] | -1;
  if (c >= 0 && c < 56) lcd.soloContatto(c); else if (i >= 0 && i < N_IND && b >= 0 && b < 8) lcd.soloPunto(i, b); else return errore("Valore fuori intervallo");
  stato = CALIBRA; tStato = millis(); ok();
}
void apiMappa() {
  if (!autorizzato()) return;
  if (web.method() == HTTP_GET) { JsonDocument d; for (uint16_t m : lcd.mappa) d.add(m == LIBERO ? -1 : (int)m); String o; serializeJson(d, o); return web.send(200, "application/json", o); }
  JsonDocument d; if (!corpo(d)) return; if (d.size() != N_PUNTI) return errore("La mappa deve avere 281 valori");
  uint16_t n[N_PUNTI]; for (int i = 0; i < N_PUNTI; i++) { int v = d[i] | -1; if (v >= N_IND * 8) return errore("Valore fuori intervallo"); n[i] = v < 0 ? LIBERO : v; }
  memcpy(lcd.mappa, n, sizeof n); pref.putBytes("mappa", n, sizeof n); ok();
}
void apiTasti() { if (!autorizzato()) return; stato = IMPARA; passo = 0; tStato = millis(); ok(); }
bool caricaOk = false;
void otaFile() {
  HTTPUpload &u = web.upload();
  if (u.status == UPLOAD_FILE_START) caricaOk = (!lcd.calibrati() || web.header("X-Token") == cfg.token) && Update.begin(UPDATE_SIZE_UNKNOWN);
  else if (u.status == UPLOAD_FILE_WRITE && caricaOk) caricaOk = Update.write(u.buf, u.currentSize) == u.currentSize;
  else if (u.status == UPLOAD_FILE_END && caricaOk) caricaOk = Update.end(true);
  else if (u.status == UPLOAD_FILE_ABORTED) { Update.abort(); caricaOk = false; }
}
void otaFine() { if (!caricaOk) return errore("Aggiornamento non riuscito"); ok(); delay(500); ESP.restart(); }

void avviaServer() {
  static const char *h[] = {"X-Token"}; web.collectHeaders(h, 1);
  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html; charset=utf-8", PAGINA); });
  web.on("/api/stato", HTTP_GET, apiStato); web.on("/api/config", HTTP_POST, apiConfig); web.on("/api/wifi", HTTP_POST, apiWifi);
  web.on("/api/pin", HTTP_POST, apiPin); web.on("/api/login", HTTP_POST, apiLogin); web.on("/api/messaggio", HTTP_POST, apiMessaggio);
  web.on("/api/calibra", HTTP_POST, apiCalibra); web.on("/api/mappa", apiMappa); web.on("/api/tasti", HTTP_POST, apiTasti); web.on("/api/associa", HTTP_POST, apiAssocia); web.on("/api/aggiorna", HTTP_POST, otaFine, otaFile);
  web.onNotFound([] { if (punto) { web.sendHeader("Location", "http://192.168.4.1/"); web.send(302); } else web.send(404, "text/plain", "Non trovato"); });
  web.begin(); serverOn = true;
}
void puntoAccesso() {
  char n[20]; snprintf(n, sizeof n, "TigerClock-%04X", (unsigned)(ESP.getEfuseMac() >> 32 & 0xFFFF));
  WiFi.mode(cfg.ssid.isEmpty() ? WIFI_AP : WIFI_AP_STA); WiFi.softAP(n, "tigerclock"); dns.start(53, "*", WiFi.softAPIP()); punto = true;
  Serial.printf("Rete %s, password tigerclock, pagina http://192.168.4.1\n", n); messaggio(String("WIFI ") + n);
}
// Con la USB: rete sempre attiva, senza mai bloccare l'orologio
void reteUsb() {
  static uint32_t inizio = 0, provato = 0; static bool detto = false;
  if (!serverOn) { if (cfg.ssid.isEmpty()) puntoAccesso(); else { WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str()); avviaNtp(); } avviaServer(); if (seriale.isEmpty()) identita(true); inizio = millis(); }
  if (punto) dns.processNextRequest();
  web.handleClient();
  if (WiFi.status() == WL_CONNECTED) {
    if (punto) { dns.stop(); WiFi.softAPdisconnect(true); punto = false; }      // la rete di casa e' tornata
    if (!detto) { detto = true; MDNS.begin("tigerclock"); Serial.printf("http://%s  oppure http://tigerclock.local\n", WiFi.localIP().toString().c_str()); messaggio(WiFi.localIP().toString()); }
    if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) { ultimoSync = time(nullptr); ricalcola(); }
    if (stato == NORMALE && oraValida() && time(nullptr) - meteoQ > 900 && (!provato || millis() - provato > 60000)) { provato = millis(); meteoAggiorna(); }
    if (oraValida()) cloudGiro();
  } else if (!punto && !detto && millis() - inizio > 25000) puntoAccesso();          // password cambiata o rete assente
}

// ---------- tasti: breve al rilascio, lunga dopo 3 s (come l'originale), ripetizione in regolazione
enum Tasto : uint8_t { T_TIME, T_ALARM, T_SU, T_GIU, T_SOPRA, N_TASTI };
const uint8_t P1[4] = PIN_P1;

uint8_t leggiCoppia() {                                       // fili uniti dal tasto premuto, 0 se nessuno
  uint8_t r = 0;
  for (int i = 0; i < 3 && !r; i++) {
    pinMode(P1[i], OUTPUT); digitalWrite(P1[i], LOW); delayMicroseconds(20);
    for (int j = i + 1; j < 4; j++) if (!digitalRead(P1[j])) { r = 1 << i | 1 << j; break; }
    pinMode(P1[i], INPUT_PULLUP); delayMicroseconds(20);
  }
  return r;
}
void impara(uint8_t c) {                                      // al rilascio di ogni tasto, nell'ordine TIME ALARM UP DOWN
  static uint8_t nuove[4], prima = 0; static uint32_t da = 0;
  if (c != prima) { uint8_t x = prima; bool buono = x && millis() - da > 25; prima = c; da = millis();
    for (int i = 0; i < passo; i++) buono &= nuove[i] != x;
    if (buono) { nuove[passo++] = x; tStato = millis(); if (passo == 4) { memcpy(coppie, nuove, 4); pref.putBytes("tasti", coppie, 4); stato = NORMALE; tStato = millis(); messaggio("OK"); } } }
}

void vai(Stato n, uint8_t p = 0) { stato = n; passo = p; tStato = millis(); }
void fineOra() { reg.tm_sec = 0; reg.tm_isdst = -1; struct timeval tv = {mktime(&reg), 0}; settimeofday(&tv, nullptr); rinvio = 0; ricalcola(); }
int giorniMese() { struct tm t = reg; t.tm_mon++; t.tm_mday = 0; t.tm_hour = 12; t.tm_isdst = -1; mktime(&t); return t.tm_mday; }
void regola(int d) {
  auto giro = [](int v, int d, int lo, int hi) { int n = hi - lo + 1; return lo + ((v - lo + d) % n + n) % n; };
  tStato = millis();
  if (stato == REG_SV) { Sveglia &x = cfg.sv[quale]; if (!passo) x.h = giro(x.h, d, 0, 23); else x.m = giro(x.m, d, 0, 59); return; }
  switch (passo) { case 0: cfg.h24 = !cfg.h24; break; case 1: reg.tm_hour = giro(reg.tm_hour, d, 0, 23); break; case 2: reg.tm_min = giro(reg.tm_min, d, 0, 59); break;
    case 3: reg.tm_year = giro(reg.tm_year, d, 126, 199); break; case 4: reg.tm_mon = giro(reg.tm_mon, d, 0, 11); break; case 5: reg.tm_mday = giro(reg.tm_mday, d, 1, giorniMese()); }
  if (passo >= 3) reg.tm_mday = min(reg.tm_mday, giorniMese());
}
void zitto(bool rimanda) { suono(0); rinvio = rimanda ? time(nullptr) + SNOOZE_MIN * 60 : 0; ricalcola(); vai(NORMALE); if (rimanda) messaggio("ZZZ"); }

void premuto(uint8_t t, bool lungo) {
  Serial.printf("tasto %u %s\n", t, lungo ? "lungo" : "breve"); sveglio();
  if (stato == SUONA) { if (t == T_SOPRA || t == T_ALARM) zitto(t == T_SOPRA); return; }   // come l'originale: sopra rimanda, ALARM spegne
  if (stato == CALIBRA || stato == IMPARA) return;
  if (t == T_SOPRA) { if (stato == REG_SV) { salva(); ricalcola(); } vai(NORMALE); if (lungo) cloudAssocia(); return; }   // breve: solo accende lo schermo
  if (stato == REG_ORA || stato == REG_SV) {
    if (t == T_SU || t == T_GIU) return regola(t == T_SU ? 1 : -1);
    tStato = millis();
    if (stato == REG_ORA && t == T_TIME && !lungo && ++passo > 5) { fineOra(); salva(); vai(NORMALE); }
    if (stato == REG_SV && t == T_ALARM && !lungo && ++passo > 1) { cfg.sv[quale].attiva = 1; salva(); ricalcola(); vai(VEDI_SV); }
    return;
  }
  switch (t) {
    case T_TIME: if (lungo) { time_t o = time(nullptr); reg = *localtime(&o); if (!oraValida()) { reg.tm_year = 126; reg.tm_mon = 11; reg.tm_mday = 16; } vai(REG_ORA); }
                 else { cfg.ruota = !cfg.ruota; salva(); vai(NORMALE); messaggio(cfg.ruota ? "dP-1" : "dP-2"); } break;
    case T_ALARM: if (lungo && stato == VEDI_SV) vai(REG_SV); else if (lungo) { quale = 0; vai(VEDI_SV); } else { if (stato == VEDI_SV && ++quale > 1) { quale = 0; vai(NORMALE); } else { if (stato != VEDI_SV) quale = 0; vai(VEDI_SV); } } break;
    case T_SU: { uint8_t v = ((cfg.sv[0].attiva | cfg.sv[1].attiva << 1) + 1) & 3; cfg.sv[0].attiva = v & 1; cfg.sv[1].attiva = v >> 1; rinvio = 0; salva(); ricalcola(); } break;
    case T_GIU: cfg.celsius = !cfg.celsius; salva(); vai(NORMALE, 2); break;              // mostra subito la temperatura
  }
}
void tasti() {
  static uint32_t giu[N_TASTI], rip[N_TASTI]; static bool fatto[N_TASTI]; uint32_t ora = millis(); uint8_t c = leggiCoppia();
  if (stato == IMPARA) { sveglio(); return impara(c); }
  for (int i = 0; i < N_TASTI; i++) {
    bool p = i == T_SOPRA ? !digitalRead(PIN_SOPRA) : c == coppie[i];
    if (p && !giu[i]) { giu[i] = ora ? ora : 1; fatto[i] = false; }
    else if (p && !fatto[i] && ora - giu[i] > LUNGO_MS) { fatto[i] = true; rip[i] = ora; premuto(i, true); }
    else if (p && fatto[i] && (i == T_SU || i == T_GIU) && (stato == REG_ORA || stato == REG_SV) && ora - rip[i] > 120) { rip[i] = ora; regola(i == T_SU ? 1 : -1); sveglio(); }
    else if (!p && giu[i]) { if (!fatto[i] && ora - giu[i] > 25) premuto(i, false); giu[i] = 0; }
  }
  static bool tp = false; bool t = !digitalRead(PIN_TOCCO);   // tocco sul case
  if (t && !tp && stato == NORMALE && (int32_t)(attivoFino - ora) <= 0) { faccia = F_SPIRALE; tFaccia = ora; }
  if (t) sveglio();
  tp = t;
}

// ---------- schermo
void disegna() {
  uint32_t ms = millis(); time_t ora = time(nullptr); struct tm t = *localtime(&ora); bool lampo = ms / 400 % 2;
  if (stato == CALIBRA) return;
  s.pulisci();
  if (!pin.isEmpty() && (int32_t)(pinFino - ms) > 0) { quattro(s, pin.c_str()); return lcd.mostra(s); }
  bool rete = WiFi.status() == WL_CONNECTED;
  s.icone = iconeBase({(uint8_t)(cfg.sv[0].attiva | cfg.sv[1].attiva << 1), (uint8_t)(stato == SUONA ? suonata : 0), rete, serverOn && !rete, rinvio > ora}, lampo);
  switch (stato) {
    case REG_ORA:
      if (passo == 0) quattro(s, cfg.h24 ? "24Hr" : "12Hr");
      else if (passo < 3) { s.icone = IC_ORA; disegnaOra(s, reg.tm_hour, reg.tm_min, cfg.h24, true, passo != 1 || lampo, passo != 2 || lampo); }
      else if (passo == 3) { char y[8]; snprintf(y, sizeof y, "%04d", (reg.tm_year + 1900) % 10000); if (lampo) quattro(s, y); }
      else disegnaData(s, reg.tm_mday, reg.tm_mon + 1, passo != 5 || lampo, passo != 4 || lampo);
      break;
    case VEDI_SV: case REG_SV: {
      const Sveglia &x = cfg.sv[quale]; s.icone = quale ? IC_SV2 : IC_SV1; bool r = stato == REG_SV;
      if (!r) { if (lampo || ms - tStato < 400) disegnaSveglia(s, quale + 1); break; }      // icona che lampeggia, poi tieni premuto ALARM
      disegnaOra(s, x.h, x.m, cfg.h24, true, !r || passo != 0 || lampo, !r || passo != 1 || lampo); break; }
    case IMPARA: { static const char *const n[] = {"TIME", "ALARM", "UP", "DOWN"}; disegnaTesto(s, n[passo & 3], 1); break; }
    case SUONA: if (ms / 2000 % 2) disegnaFaccia(s, F_OCCHI, ms / 250); else disegnaOra(s, t.tm_hour, t.tm_min, cfg.h24, true); break;
    default:
      if (!testo.isEmpty()) {
        int x = larghezza(testo.c_str()) <= 22 ? 1 : 21 - (int)((ms - tTesto) / 70);
        if (x < -larghezza(testo.c_str()) || (x == 1 && ms - tTesto > 2000)) testo = ""; else { disegnaTesto(s, testo.c_str(), x); break; }
      }
      if (tFaccia && ms - tFaccia < 1600) { disegnaFaccia(s, faccia, (ms - tFaccia) / 150); break; }
      tFaccia = 0;
      if (!oraValida()) { quattro(s, "----"); break; }
      if (t.tm_min == 0 && t.tm_sec < 5) { disegnaFaccia(s, (Faccia)(t.tm_hour % F_N), ms / 250); break; }   // allo scoccare dell'ora
      // passo 2 = temperatura chiesta col tasto; altrimenti giro: ora 8 s, data 3, stanza 3, meteo 4
      { uint32_t f = cfg.ruota ? (ms - tStato) / 1000 % 18 : 0; bool m = meteoC >= 0 && ora - meteoQ < 86400;
        if (passo == 2 && ms - tStato > 3000) vai(NORMALE);
        if (passo == 2 || (f >= 11 && f < 14)) { if (!isnan(tempStanza)) { disegnaTemp(s, tempStanza, cfg.celsius); break; } if (passo == 2 && m) { disegnaMeteo(s, daWmo(meteoC), meteoT, cfg.celsius); break; } }
        else if (f >= 8 && f < 11) { disegnaData(s, t.tm_mday, t.tm_mon + 1); break; }
        else if (f >= 14 && m) { disegnaMeteo(s, daWmo(meteoC), meteoT, cfg.celsius); break; } }
      if (lampo || cfg.ssid.isEmpty() || ora - ultimoSync < 2 * 86400) s.icone |= IC_ORA;      // lampeggia se l'ora non si aggiorna da 2 giorni
      disegnaOra(s, t.tm_hour, t.tm_min, cfg.h24, ms / 500 % 2);
  }
  lcd.mostra(s);
}

// ---------- sonno (solo a pile)
void dormi() {
  luce(0); suono(0); lcd.spegni(); WiFi.mode(WIFI_OFF);
  uint64_t maschera = 0; uint8_t bassi = filiBassi(coppie, 4);
  for (int i = 0; i < 4; i++) if (bassi >> i & 1) { pinMode(P1[i], OUTPUT); digitalWrite(P1[i], LOW); gpio_hold_en((gpio_num_t)P1[i]); }
  delayMicroseconds(20);
  for (uint8_t p : {P1[0], P1[1], P1[2], P1[3], (uint8_t)PIN_SOPRA, (uint8_t)PIN_TOCCO}) {
    if (!digitalRead(p)) continue;                  // tenuto basso da noi, o gia' chiuso: sveglierebbe subito
    maschera |= 1ULL << p; rtc_gpio_pullup_en((gpio_num_t)p); rtc_gpio_pulldown_dis((gpio_num_t)p);
  }
  if (maschera) esp_sleep_enable_ext1_wakeup(maschera, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_USB, 1);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);       // tiene attive le resistenze di pull-up
  gpio_hold_en((gpio_num_t)PIN_SOPRA_COM); gpio_hold_en((gpio_num_t)PIN_LCD_EN);
  time_t ora = time(nullptr), q = max(ultimoSync, ultimoTentativo) + (oraValida() ? SYNC_ORE : 1) * 3600; ricalcola();   // senza ora riprova ogni ora
  if (prossima) {                                   // poco prima della sveglia rimette l'ora giusta
    time_t pre = prossima - 900; if (pre > ora && pre < q && pre - ultimoSync > 3 * 3600) q = pre;
    if (prossima - 2 < q) q = prossima - 2;
  }
  int64_t sec = max<int64_t>(1, (int64_t)q - ora);
  esp_sleep_enable_timer_wakeup(sec * 1000000ULL); Serial.flush(); esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  gpio_hold_dis((gpio_num_t)PIN_SOPRA_COM); gpio_hold_dis((gpio_num_t)PIN_LCD_EN);
  for (uint8_t p : P1) gpio_hold_dis((gpio_num_t)p);
  for (uint8_t p : {P1[0], P1[1], P1[2], P1[3], (uint8_t)PIN_SOPRA, (uint8_t)PIN_TOCCO}) { rtc_gpio_deinit((gpio_num_t)p); pinMode(p, INPUT_PULLUP); }
  rtc_gpio_deinit((gpio_num_t)PIN_USB); pinMode(PIN_USB, INPUT);
  for (uint8_t p : {PIN_SOPRA_COM, PIN_LCD_EN, PIN_NTC_P}) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  ledcAttach(PIN_LUCE, 5000, 8); ledcAttach(PIN_BUZZER, 2700, 10); suono(0);
  pref.begin("tiger"); carica(); lcd.leggiMappa(pref); if (pref.getBytesLength("tasti") == 4) pref.getBytes("tasti", coppie, 4);
  setenv("TZ", cfg.tz.c_str(), 1); tzset(); ricalcola(); identita(false);

  bool timer = esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_TIMER);
  if (timer && !usb() && (!prossima || prossima - time(nullptr) > 60)) {            // solo aggiornamento, a luce spenta
    syncPile(); if (!prossima || time(nullptr) < prossima - 3) dormi();             // se intanto e' ora, prosegue e suona
  }
  lcd.accendi(); if (!lcd.ok) Serial.println("LCD: l'HT16C24A non risponde");
  if (!usb() && !oraValida() && !ultimoTentativo && !cfg.ssid.isEmpty()) {          // pile appena cambiate: cerca subito l'ora
    disegnaTesto(s, "WIFI", 1); lcd.mostra(s); luce(cfg.luce); syncPile(); ricalcola();
  }
  leggiTemp(); sveglio(); tStato = millis();
  if (!timer) { faccia = F_SPIRALE; tFaccia = millis(); }
  if (!usb() && pileMv() < PILE_SCARICHE_MV) messaggio("PILE SCARICHE");
  Serial.printf("TigerClock %s - pixel calibrati %d/%d\n", VERSIONE, lcd.calibrati(), N_PUNTI);
}

void loop() {
  static uint32_t tT = 0, tD = 0; uint32_t ms = millis(); time_t ora = time(nullptr);
  tasti();
  if (usb()) { reteUsb(); sveglio(); }
  if (prossima && ora >= prossima) { if (ora - prossima < 120) {
      if (prossima != rinvio) { struct tm p = *localtime(&prossima); suonata = 0; for (int i = 0; i < 2; i++) if (cfg.sv[i].attiva && cfg.sv[i].h == p.tm_hour && cfg.sv[i].m == p.tm_min) suonata |= 1 << i; }
      rinvio = 0; vai(SUONA);
    } prossima = 0; ricalcola(); }
  ms = millis();     // tasti e sveglia possono aver appena cambiato tStato: con il vecchio ms la differenza andrebbe sotto zero
  if (stato == SUONA) {
    sveglio(); uint32_t f = (ms - tStato) % 1000; suono(f < 100 || (f >= 200 && f < 300) || (f >= 400 && f < 500) ? 2700 : 0);
    if (ms - tStato > SUONA_MAX_S * 1000UL) zitto(true);
  } else if (stato == CALIBRA) { if (ms - tStato > 600000) vai(NORMALE); }
  else if (stato != NORMALE && ms - tStato > 15000) { if (stato == REG_SV) { salva(); ricalcola(); } vai(NORMALE); }
  if (ms - tT > 30000) { tT = ms; leggiTemp(); }
  if (ms - tD > 60) { tD = ms; disegna(); }
  bool su = (int32_t)(attivoFino - ms) > 0; luce(su ? cfg.luce : 0);
  if (!su && !usb()) dormi();
  delay(5);
}
