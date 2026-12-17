// Numero di serie della scheda e collegamento all'account sul sito.
// Nella eFuse (scrivibile una sola volta) c'e' un segreto casuale di 128 bit. Il seriale e' ricavato dal suo SHA-256:
// il sito lo ricalcola, quindi conoscere il seriale stampato non basta per fingersi la sveglia.
#pragma once
#include <atomic>
#include <esp_efuse.h>
#include <esp_efuse_table.h>
#include <esp_random.h>
#include <SHA2Builder.h>

String seriale, segreto, codice; bool associato = false;
uint32_t cloudUltimo = 0, associaFino = 0;
struct { String url, cfgInviata, invio, risposta; int esito = 0; std::atomic<uint8_t> fase{0}; } rc;   // fase: 0 libera, 1 in corso, 2 risposta pronta

String hex(const uint8_t *p, size_t n) { static const char c[] = "0123456789abcdef"; String s; s.reserve(n * 2); for (size_t i = 0; i < n; i++) { s += c[p[i] >> 4]; s += c[p[i] & 15]; } return s; }
bool daHex(const char *s, uint8_t *p, size_t n) {
  if (!s || strlen(s) != n * 2) return false;
  for (size_t i = 0; i < n * 2; i++) { const char *q = strchr("0123456789abcdef", s[i]); if (!q) return false; int v = q - "0123456789abcdef"; p[i / 2] = i & 1 ? p[i / 2] | v : v << 4; }
  return true;
}

// Crea il segreto solo con la radio accesa: senza, i numeri casuali dell'ESP32 sono prevedibili
bool identita(bool crea) {
  uint8_t b[16] = {0}, v[16] = {0}, h[32];
  if (esp_efuse_read_field_blob(ESP_EFUSE_USER_DATA, b, 128) != ESP_OK) return false;
  if (!memcmp(b, v, 16)) {
    if (!crea) return false;
    esp_fill_random(v, 16); if (esp_efuse_write_field_blob(ESP_EFUSE_USER_DATA, v, 128) != ESP_OK) return false;
    if (esp_efuse_read_field_blob(ESP_EFUSE_USER_DATA, b, 128) != ESP_OK || memcmp(b, v, 16)) return false;
  }
  segreto = hex(b, 16); SHA256Builder sha; sha.begin(); sha.add(b, 16); sha.calculate(); sha.getBytes(h);
  static const char A[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"; uint64_t n = 0; for (int i = 0; i < 8; i++) n = n << 8 | h[i];
  seriale = "TC"; for (int i = 0; i < 12; i++) { if (i % 4 == 0) seriale += '-'; seriale += A[n >> (59 - i * 5) & 31]; }
  Serial.printf("Seriale %s\n", seriale.c_str()); return true;
}

// ---------- impostazioni: stesso controllo per la pagina della sveglia e per il cloud
const char *applica(JsonVariantConst d) {
  Config n = cfg;
  n.h24 = d["h24"] | n.h24; n.celsius = d["celsius"] | n.celsius; n.ruota = d["ruota"] | n.ruota;
  n.luce = constrain(d["luce"] | (int)n.luce, 5, 255); n.corr = constrain(d["corr"] | n.corr, -15.f, 15.f);
  n.lat = d["lat"] | n.lat; n.lon = d["lon"] | n.lon; if (!(fabsf(n.lat) <= 90 && fabsf(n.lon) <= 180)) return "Coordinate non valide";
  n.citta = d["citta"] | n.citta.c_str(); n.tz = d["tz"] | n.tz.c_str(); if (n.citta.length() > 80 || n.tz.length() > 60) return "Testo troppo lungo";
  for (int i = 0; i < 2; i++) { JsonVariantConst v = d["sveglie"][i]; if (v.isNull()) continue; int h = v["h"] | -1, m = v["m"] | -1; if (h < 0 || h > 23 || m < 0 || m > 59) return "Ora della sveglia non valida"; n.sv[i] = {(uint8_t)h, (uint8_t)m, (uint8_t)(v["attiva"] | false)}; }
  bool posto = n.lat != cfg.lat || n.lon != cfg.lon; cfg = n;
  setenv("TZ", cfg.tz.c_str(), 1); tzset(); salva(); ricalcola(); if (posto) meteoQ = 0;
  return nullptr;
}
String cfgCloud() {                       // la password del Wi-Fi resta solo sulla sveglia
  JsonDocument d; d["h24"] = cfg.h24; d["celsius"] = cfg.celsius; d["ruota"] = cfg.ruota; d["luce"] = cfg.luce; d["corr"] = cfg.corr;
  d["citta"] = cfg.citta; d["tz"] = cfg.tz; d["lat"] = cfg.lat; d["lon"] = cfg.lon;
  for (auto &x : cfg.sv) { JsonObject o = d["sveglie"].add<JsonObject>(); o["h"] = x.h; o["m"] = x.m; o["attiva"] = (bool)x.attiva; }
  d["mappa"] = lcd.calibrati() ? hex((const uint8_t *)lcd.mappa, sizeof lcd.mappa) : String(""); d["tasti"] = hex(coppie, 4);
  String o; serializeJson(d, o); return o;
}

// ---------- scambio: partono solo i campi cambiati dall'ultima volta, torna la configurazione completa se sul sito e' diversa
// shortcut: le due sveglie viaggiano insieme; se le cambi sul sito e sulla sveglia tra due scambi, vince la sveglia
bool cloudPrepara() {
  if (seriale.isEmpty() || cfg.cloud.isEmpty()) return false;
  String ora = cfgCloud(), prima = pref.getString("snap", ""); JsonDocument a, b, r; deserializeJson(a, ora); deserializeJson(b, prima);
  r["seriale"] = seriale; r["segreto"] = segreto; r["versione"] = VERSIONE; r["rev"] = pref.getUInt("rev", 0); r["prima"] = prima.isEmpty(); r["usb"] = usb();
  r["associa"] = (int32_t)(associaFino - millis()) > 0; r["pile"] = pileMv(); if (!isnan(tempStanza)) r["stanza"] = tempStanza;
  JsonObject m = r["modifiche"].to<JsonObject>();
  for (JsonPair p : a.as<JsonObject>()) if (b[p.key()] != p.value()) m[p.key()] = p.value();
  rc.cfgInviata = ora; rc.invio = ""; serializeJson(r, rc.invio); rc.url = cfg.cloud + "/dispositivo.php"; rc.risposta = ""; return true;
}
void cloudInvia() {
  NetworkClientSecure c; c.setCACertBundle(ca_inizio, ca_fine - ca_inizio);
  HTTPClient h; h.setConnectTimeout(6000); h.setTimeout(8000); rc.esito = -1;
  if (h.begin(c, rc.url)) { h.addHeader("Content-Type", "application/json"); rc.esito = h.POST(rc.invio); if (rc.esito == 200) rc.risposta = h.getString(); }
  h.end();
}
void cloudRicevi() {
  bool chiesto = (int32_t)(associaFino - millis()) > 0; JsonDocument d;
  if (rc.esito != 200 || deserializeJson(d, rc.risposta) || !d["associato"].is<bool>()) { Serial.printf("Cloud: errore %d\n", rc.esito); if (chiesto && testo.isEmpty()) messaggio("CLOUD NON RISPONDE"); return; }
  bool ora = d["associato"]; codice = d["codice"] | "";
  if (!ora) {
    associato = false; if (pref.getUInt("rev", 0)) { pref.putUInt("rev", 0); pref.putString("snap", ""); }      // tolta dall'account
    if (chiesto && !codice.isEmpty() && testo.isEmpty()) messaggio(String("CODICE ") + codice); return;
  }
  if (chiesto) { associaFino = 0; messaggio(associato ? "GIA COLLEGATA" : "COLLEGATA"); }
  associato = true;
  JsonVariantConst k = d["config"];
  if (k.is<JsonObjectConst>() && rc.url == cfg.cloud + "/dispositivo.php" && stato == NORMALE && cfgCloud() == rc.cfgInviata) {     // se nel frattempo e' cambiata, si riprova al giro dopo
    if (const char *e = applica(k)) { Serial.printf("Cloud: %s\n", e); return; }
    uint16_t n[N_PUNTI]; uint8_t t[4]; bool buona = daHex(k["mappa"], (uint8_t *)n, sizeof n);
    for (uint16_t x : n) if (buona && x != LIBERO && x >= N_IND * 8) buona = false;
    if (buona && memcmp(n, lcd.mappa, sizeof n)) { memcpy(lcd.mappa, n, sizeof n); pref.putBytes("mappa", n, sizeof n); }
    if (daHex(k["tasti"], t, 4) && memcmp(t, coppie, 4)) { memcpy(coppie, t, 4); pref.putBytes("tasti", t, 4); }
    pref.putString("snap", cfgCloud()); pref.putUInt("rev", d["rev"] | 0u);
  }
  const char *m = d["messaggio"] | ""; if (*m) messaggio(m);
}
void cloudTask(void *) { cloudInvia(); rc.fase = 2; vTaskDelete(nullptr); }
void cloudGiro() {                        // con la USB: ogni minuto, ogni 5 secondi mentre si abbina
  if (rc.fase == 2) { cloudRicevi(); rc.fase = 0; return; }
  if (rc.fase || stato != NORMALE || (cloudUltimo && millis() - cloudUltimo < ((int32_t)(associaFino - millis()) > 0 ? 5000u : 60000u))) return;
  cloudUltimo = max<uint32_t>(1, millis()); if (!cloudPrepara()) return;
  rc.fase = 1; if (xTaskCreate(cloudTask, "cloud", 12288, nullptr, 1, nullptr) != pdPASS) rc.fase = 0;      // in parallelo: orologio e tasti non si fermano
}
void cloudAssocia() {
  if (cfg.cloud.isEmpty()) return messaggio("CLOUD DA IMPOSTARE"); if (!usb()) return messaggio("COLLEGA LA USB");
  associaFino = millis() + 600000; cloudUltimo = 0; codice = "";
}
