// Driver HT16C24A (I2C 0x3D, 1/8 duty, 1/4 bias) e mappa pixel -> (indirizzo, bit)
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include "config.h"
#include "schermo.h"

#define N_PUNTI 281                       // 273 pixel + 8 icone
#define N_IND 67                          // SEG4..SEG70
#define LIBERO 0xFFFF

class Lcd {
  uint8_t ram[68] = {0}, prima[68] = {0};
  bool cmd(uint8_t a, uint8_t b) { Wire.beginTransmission(0x3D); Wire.write(a); Wire.write(b); return Wire.endTransmission() == 0; }
public:
  uint16_t mappa[N_PUNTI];                // (indirizzo << 3 | bit), LIBERO se non calibrato
  bool ok = false;

  void leggiMappa(Preferences &p) { if (p.getBytes("mappa", mappa, sizeof mappa) != sizeof mappa) memset(mappa, 0xFF, sizeof mappa); }
  int calibrati() const { int n = 0; for (uint16_t m : mappa) n += m != LIBERO; return n; }

  void accendi() {
    Wire.begin(PIN_SDA, PIN_SCL, 400000); delay(2);
    ok = cmd(0x86, 0x00) && cmd(0x82, 0x03) && cmd(0x8A, 0x00) && cmd(0x88, 0x00);   // 80 Hz, 1/8 duty 1/4 bias, VLCD esterna, niente lampeggio
    invia(); cmd(0x84, 0x03);
    digitalWrite(PIN_LCD_EN, HIGH);       // la VLCD va data dopo la VDD
  }
  void spegni() { digitalWrite(PIN_LCD_EN, LOW); delay(5); cmd(0x84, 0x00); }
  void invia() { Wire.beginTransmission(0x3D); Wire.write(0x80); Wire.write(0x00); Wire.write(ram, sizeof ram); Wire.endTransmission(); memcpy(prima, ram, sizeof ram); }

  void mostra(const Schermo &s) {
    memset(ram, 0, sizeof ram);
    auto su = [&](int i) { uint16_t m = mappa[i]; if (m != LIBERO) ram[m >> 3] |= 1 << (m & 7); };
    for (int y = 0; y < 13; y++) for (int x = 0; x < 21; x++) if (s.acceso(x, y)) su(y * 21 + x);
    for (int i = 0; i < 8; i++) if (s.icone >> i & 1) su(273 + i);
    if (memcmp(prima, ram, sizeof ram)) invia();
  }
  // Calibrazione: un solo segmento, oppure un intero contatto contro tutti gli altri
  void soloPunto(int ind, int bit) { memset(ram, 0, sizeof ram); ram[ind] = 1 << bit; invia(); }
  void soloContatto(int c) {              // 0-27 = T1..T28, 28-55 = B1..B28
    memset(ram, 0, sizeof ram); ram[c < 28 ? c : 94 - c] = 0xFF; invia();
  }
};
