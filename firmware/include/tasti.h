// I 4 tasti arrivano su 4 fili senza comune: ogni tasto chiude una coppia di fili (maschera a 4 bit).
#pragma once
#include <stdint.h>
// Fili da tenere bassi nel sonno perche' ogni tasto ne unisca uno basso e uno letto; se impossibile, copre piu' tasti che puo'.
inline uint8_t filiBassi(const uint8_t *coppie, int n) {
  uint8_t best = 0; int top = -1;
  for (uint8_t m = 1; m < 15; m++) {
    int k = 0; for (int i = 0; i < n; i++) { uint8_t c = coppie[i] & m; k += c && c != coppie[i]; }
    if (k > top) { top = k; best = m; }
  }
  return best;
}
