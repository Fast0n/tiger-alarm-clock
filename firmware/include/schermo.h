// Disegno sulla matrice 21x13 + 8 icone. Nessuna dipendenza da Arduino: si prova anche sul PC.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <initializer_list>

enum Icona : uint8_t { IC_AM = 1, IC_PM = 2, IC_ORA = 4, IC_SV1 = 8, IC_SV2 = 16, IC_RETE = 32, IC_ZZZ = 64, IC_TEMP = 128 };
enum Meteo : uint8_t { M_SOLE, M_POCO, M_NUVOLE, M_NEBBIA, M_PIOGGIA, M_NEVE, M_TEMPORALE };

struct Schermo {
  uint32_t r[13] = {0};   // bit 0 = colonna 1
  uint8_t icone = 0;
  void pulisci() { memset(r, 0, sizeof r); icone = 0; }
  void punto(int x, int y) { if (x >= 0 && x < 21 && y >= 0 && y < 13) r[y] |= 1UL << x; }
  bool acceso(int x, int y) const { return r[y] >> x & 1; }
};

// --- caratteri a 7 segmenti, alti 7
inline uint8_t segmenti(char c) {
  static const uint8_t n[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
  if (c >= '0' && c <= '9') return n[c - '0'];
  switch (c) { case 'A': return 0x77; case 'C': return 0x39; case 'd': return 0x5E; case 'F': return 0x71; case 'H': return 0x76;
    case 'P': return 0x73; case 'r': return 0x50; case 'L': return 0x38; case 'o': return 0x5C; case 'n': return 0x54; case '-': return 0x40; }
  return 0;
}
inline void grande(Schermo &s, int x, int y, int w, char c) {
  uint8_t g = segmenti(c);
  for (int i = 0; i < w; i++) { if (g & 1) s.punto(x + i, y); if (g & 64) s.punto(x + i, y + 3); if (g & 8) s.punto(x + i, y + 6); }
  for (int i = 0; i < 4; i++) {
    if (g & 32) s.punto(x, y + i); if (g & 2) s.punto(x + w - 1, y + i);
    if (g & 16) s.punto(x, y + 3 + i); if (g & 4) s.punto(x + w - 1, y + 3 + i);
  }
}
// quattro caratteri larghi 4: colonne 0, 5, 12, 17
inline void quattro(Schermo &s, const char *t) {
  static const int x[4] = {0, 5, 12, 17};
  for (int i = 0; i < 4 && t[i]; i++) grande(s, x[i], 4, 4, t[i]);
}
inline void disegnaOra(Schermo &s, int h, int m, bool h24, bool puntini, bool vediH = true, bool vediM = true) {
  if (!h24) { s.icone |= h < 12 ? IC_AM : IC_PM; h = h % 12 ? h % 12 : 12; }
  char t[12]; snprintf(t, sizeof t, "%2d%02d", h % 100, m % 100);
  if (!vediH) t[0] = t[1] = ' ';
  if (!vediM) t[2] = t[3] = ' ';
  quattro(s, t);
  if (puntini) { s.punto(10, 6); s.punto(10, 8); }
}
inline void disegnaData(Schermo &s, int g, int m, bool vediG = true, bool vediM = true) {
  char t[12]; snprintf(t, sizeof t, "%2d%2d", g % 100, m % 100);
  if (!vediG) t[0] = t[1] = ' ';
  if (!vediM) t[2] = t[3] = ' ';
  quattro(s, t); s.punto(10, 10);
}
inline float converti(float c, bool celsius) { return celsius ? c : c * 9 / 5 + 32; }
inline void disegnaTemp(Schermo &s, float c, bool celsius) {
  float v = converti(c, celsius); s.icone |= IC_TEMP;
  char t[8];
  if (v >= 0 && v < 99.95f) { snprintf(t, sizeof t, "%4.1f", v); grande(s, 0, 4, 3, t[0]); grande(s, 4, 4, 3, t[1]); s.punto(8, 10); grande(s, 10, 4, 3, t[3]); }
  else { snprintf(t, sizeof t, "%3d", (int)(v < 0 ? v - .5f : v + .5f)); for (int i = 0; i < 3; i++) grande(s, 1 + i * 4, 4, 3, t[i]); }
  s.punto(14, 4); s.punto(15, 4); s.punto(14, 5); s.punto(15, 5);
  grande(s, 17, 4, 4, celsius ? 'C' : 'F');
}

// --- bitmap: una stringa per riga, '#' acceso
inline void bitmap(Schermo &s, int x, int y, const char *const *b, int righe) {
  for (int j = 0; j < righe; j++) for (int i = 0; b[j][i]; i++) if (b[j][i] == '#') s.punto(x + i, y + j);
}
inline Meteo daWmo(int c) {
  if (c <= 1) return M_SOLE; if (c == 2) return M_POCO; if (c == 3) return M_NUVOLE; if (c <= 48) return M_NEBBIA;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return M_NEVE; if (c >= 95) return M_TEMPORALE; return M_PIOGGIA;
}
inline const char *nomeMeteo(Meteo m) {
  static const char *n[] = {"SERENO", "POCO NUVOLOSO", "NUVOLOSO", "NEBBIA", "PIOGGIA", "NEVE", "TEMPORALE"}; return n[m];
}
inline void disegnaMeteo(Schermo &s, Meteo m, float c, bool celsius) {
  static const char *const I[7][8] = {
    {"...#....", ".#...#..", "..###...", "#.###.#.", "..###...", ".#...#..", "...#....", "........"},
    {"...#....", ".#...#..", "..###...", "#.####..", ".##..##.", "#......#", "#......#", ".######."},
    {"........", "...##...", "..#..##.", ".#.....#", "#......#", "#......#", ".######.", "........"},
    {"........", "######..", "........", "..######", "........", "######..", "........", "..######"},
    {"..###...", ".#...##.", "#......#", ".######.", "........", ".#..#..#", "#..#..#.", "........"},
    {"..###...", ".#...##.", "#......#", ".######.", "........", "#..#..#.", "........", ".#..#..#"},
    {"..###...", ".#...##.", "#......#", ".######.", "...##...", "..##....", "...##...", "..#....."}};
  bitmap(s, 0, 4, I[m], 8);
  float v = converti(c, celsius); int n = (int)(v < 0 ? v - .5f : v + .5f);
  char t[12]; snprintf(t, sizeof t, "%3d", n);
  if (n < 0 && n > -10) { t[0] = '-'; t[1] = ' '; }
  for (int i = 0; i < 3; i++) if (t[i] == '-') { s.punto(9, 7); s.punto(10, 7); } else grande(s, 8 + i * 4, 4, 3, t[i]);
  s.punto(20, 4);
}

// --- faccine
enum Faccia : uint8_t { F_OCCHI, F_SPIRALE, F_CUORE, F_FELICE, F_SONNO, F_N };
// sveglia a pixel del libretto (icona F), con il numero 1 o 2
inline void disegnaSveglia(Schermo &s, int n) {
  static const char *const sv[12] = {"#.#.....#.#", ".##.....##.", "#.#######.#", "..#.....#..", ".#.......#.", ".#...#...#.", ".#..###..#.",
                                     ".#...#...#.", ".#..###..#.", ".#.......#.", "..#######..", ".#.......#."};
  static const char *const uno[5] = {".#.", "##.", ".#.", ".#.", "###"}, *const due[5] = {"##.", "..#", ".#.", "#..", "###"};
  bitmap(s, 3, 0, sv, 12); bitmap(s, 16, 7, n == 1 ? uno : due, 5);
}
inline void disegnaFaccia(Schermo &s, Faccia f, int q) {   // q = fotogramma
  static const char *const aperto[7] = {".#####.", "#######", "##..###", "##..###", "#######", "#######", ".#####."};
  static const char *const chiuso[7] = {".......", ".......", ".......", "#######", ".......", ".......", "......."};
  static const char *const felice[7] = {".......", "..###..", ".#...#.", "#.....#", ".......", ".......", "......."};
  static const char *const spir[7] = {".####..", "#....#.", "#.##..#", "#.#.#.#", "#.#...#", "#..###.", ".#....."};
  static const char *const cuore[9] = {"..##...##..", ".####.####.", "###########", "###########", ".#########.", "..#######..", "...#####...", "....###....", ".....#....."};
  switch (f) {
    case F_OCCHI: for (int x : {2, 12}) bitmap(s, x, 3, q % 12 == 11 ? chiuso : aperto, 7); break;
    case F_FELICE: for (int x : {2, 12}) bitmap(s, x, 4 - q % 2, felice, 7); break;
    case F_SONNO: for (int x : {2, 12}) bitmap(s, x, 4, chiuso, 7); if (q % 2) s.icone |= IC_ZZZ; break;
    case F_CUORE: bitmap(s, 5, 2 + q % 2, cuore, 9); break;
    default:
      for (int x0 : {2, 12}) for (int y = 0; y < 7; y++) for (int x = 0; x < 7; x++) if (spir[y][x] == '#') {
        int a = x, b = y; for (int k = 0; k < q % 4; k++) { int t = a; a = 6 - b; b = t; }   // ruota di 90 gradi
        s.punto(x0 + a, 3 + b);
      }
  }
}

// --- testo scorrevole 3x5: 15 bit per lettera, dall'alto a sinistra
inline uint16_t lettera(char c) {
  static const uint16_t L[26] = {0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x126A, 0x5BAD, 0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x2B73, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7};
  static const uint16_t N[10] = {0x7B6F, 0x2C97, 0x73E7, 0x72CF, 0x5BC9, 0x79CF, 0x79EF, 0x7292, 0x7BEF, 0x7BCF};
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c >= 'A' && c <= 'Z') return L[c - 'A'];
  if (c >= '0' && c <= '9') return N[c - '0'];
  switch (c) { case '.': return 0x0002; case ',': return 0x0014; case ':': return 0x0410; case '-': return 0x01C0; case '/': return 0x12A4;
    case '!': return 0x2482; case '?': return 0x7282; case '\'': return 0x2400; case '+': return 0x05D0; case '%': return 0x52A5; }
  return 0;
}
inline void disegnaTesto(Schermo &s, const char *t, int x) {
  for (; *t; t++, x += 4) { uint16_t g = lettera(*t); for (int i = 0; i < 15; i++) if (g >> (14 - i) & 1) s.punto(x + i % 3, 5 + i / 3); }
}
inline int larghezza(const char *t) { return (int)strlen(t) * 4; }

// --- icone fisse in alto, uguali su tutte le schermate (AM/PM, orologio e termometro li accendono le singole schermate)
struct StatoIcone { uint8_t attive, suona; bool rete, cercaRete, rinvio; };   // attive e suona: bit 0 = sveglia 1, bit 1 = sveglia 2
inline uint8_t iconeBase(const StatoIcone &x, bool lampo) {
  uint8_t sv = (x.attive & ~x.suona) | (lampo ? x.suona : 0);
  return (sv & 1 ? IC_SV1 : 0) | (sv & 2 ? IC_SV2 : 0) | (x.rete || (x.cercaRete && lampo) ? IC_RETE : 0) | (x.rinvio ? IC_ZZZ : 0);
}

// --- sveglie
struct Sveglia { uint8_t h, m, attiva; };
// Istante della prossima sveglia attiva dopo `ora`; 0 se nessuna. mktime sistema ora legale e fine mese.
inline time_t prossimaSveglia(time_t ora, const Sveglia *sv, int n) {
  time_t best = 0;
  for (int i = 0; i < n; i++) if (sv[i].attiva) for (int g = 0; g < 2; g++) {
    struct tm t = *localtime(&ora); t.tm_mday += g; t.tm_hour = sv[i].h; t.tm_min = sv[i].m; t.tm_sec = 0; t.tm_isdst = -1;
    time_t e = mktime(&t);
    if (e > ora) { if (!best || e < best) best = e; break; }
  }
  return best;
}
