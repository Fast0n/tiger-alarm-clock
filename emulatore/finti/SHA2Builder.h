#pragma once
#include "Arduino.h"
struct SHA256Builder { std::string d; void begin() { d.clear(); } void add(const uint8_t *p, size_t n) { d.append((const char *)p, n); } void calculate() {}
  void getBytes(uint8_t *o) {                              // messaggi fino a 55 byte
    auto r = [](uint32_t x, int n) { return x >> n | x << (32 - n); }; uint32_t k[64], h[8], w[64]; int c = 0;
    for (int p = 2; c < 64; p++) { bool primo = true; for (int q = 2; q * q <= p; q++) if (p % q == 0) primo = false; if (!primo) continue; auto f = [](long double x) { return (uint32_t)(uint64_t)((x - floorl(x)) * 4294967296.0L); }; if (c < 8) h[c] = f(sqrtl(p)); k[c++] = f(cbrtl(p)); }
    uint8_t m[64] = {0}; memcpy(m, d.data(), d.size()); m[d.size()] = 0x80; uint32_t b = d.size() * 8; m[62] = b >> 8; m[63] = b;
    for (int i = 0; i < 16; i++) w[i] = m[i * 4] << 24 | m[i * 4 + 1] << 16 | m[i * 4 + 2] << 8 | m[i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10);
    uint32_t a[8]; memcpy(a, h, 32);
    for (int i = 0; i < 64; i++) { uint32_t t = a[7] + (r(a[4], 6) ^ r(a[4], 11) ^ r(a[4], 25)) + ((a[4] & a[5]) ^ (~a[4] & a[6])) + k[i] + w[i], u = (r(a[0], 2) ^ r(a[0], 13) ^ r(a[0], 22)) + ((a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2])); memmove(a + 1, a, 28); a[4] += t; a[0] = t + u; }
    for (int i = 0; i < 32; i++) o[i] = (h[i / 4] + a[i / 4]) >> (24 - i % 4 * 8);
  } };
