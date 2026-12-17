// Prova sul PC: g++ -std=c++17 -Iinclude test/prova.cpp -o prova && ./prova
#include "schermo.h"
#include "tasti.h"
#include <assert.h>
#include <stdlib.h>
#include <functional>
static void stampa(const char *n, const Schermo &s) { printf("@%s %u\n", n, s.icone); for (int y = 0; y < 13; y++) { for (int x = 0; x < 21; x++) putchar(s.acceso(x, y) ? '#' : '.'); putchar('\n'); } }
static time_t T(int a, int me, int g, int h, int m) { struct tm t = {}; t.tm_year = a - 1900; t.tm_mon = me - 1; t.tm_mday = g; t.tm_hour = h; t.tm_min = m; t.tm_isdst = -1; return mktime(&t); }
int main() {
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
  Sveglia sv[2] = {{7, 0, 1}, {6, 30, 0}};
  assert(prossimaSveglia(T(2026, 12, 16, 6, 59), sv, 2) == T(2026, 12, 16, 7, 0));
  assert(prossimaSveglia(T(2026, 12, 16, 7, 0), sv, 2) == T(2026, 12, 17, 7, 0));   // non risuona nello stesso minuto
  assert(prossimaSveglia(T(2026, 12, 31, 23, 0), sv, 2) == T(2027, 1, 1, 7, 0));
  assert(prossimaSveglia(T(2027, 3, 27, 8, 0), sv, 2) - T(2027, 3, 27, 8, 0) == 22 * 3600);   // notte dell'ora legale: 22 ore
  sv[1].attiva = 1; assert(prossimaSveglia(T(2026, 12, 16, 1, 0), sv, 2) == T(2026, 12, 16, 6, 30));
  sv[0].attiva = sv[1].attiva = 0; assert(prossimaSveglia(T(2026, 12, 16, 1, 0), sv, 2) == 0);
  assert(daWmo(0) == M_SOLE && daWmo(3) == M_NUVOLE && daWmo(48) == M_NEBBIA && daWmo(61) == M_PIOGGIA && daWmo(75) == M_NEVE && daWmo(81) == M_PIOGGIA && daWmo(86) == M_NEVE && daWmo(95) == M_TEMPORALE);
  auto copre = [](std::initializer_list<uint8_t> c) { uint8_t b = filiBassi(c.begin(), 4); for (uint8_t x : c) if (!(x & b) || (x & b) == x) return false; return true; };
  assert(copre({0b0101, 0b1001, 0b0110, 0b1010}));   // matrice 2x2
  assert(copre({0b0011, 0b0101, 0b1010, 0b1100}));   // matrice con fili in altro ordine
  assert(copre({0b0011, 0b0110, 0b1100, 0b1001}));   // tasti in anello
  assert(iconeBase({1, 0, true, false, false}, false) == (IC_SV1 | IC_RETE));
  assert(iconeBase({3, 1, false, true, false}, true) == (IC_SV1 | IC_SV2 | IC_RETE) && iconeBase({3, 1, false, true, false}, false) == IC_SV2);   // suona la 1, cerca la rete
  assert(iconeBase({0, 0, false, false, true}, false) == IC_ZZZ);
  auto f = [](const char *n, std::function<void(Schermo &)> d) { Schermo s; d(s); stampa(n, s); };
  f("Ora 24h", [](Schermo &s) { s.icone = IC_ORA | IC_SV1; disegnaOra(s, 21, 54, true, true); });
  f("Ora 12h", [](Schermo &s) { s.icone = IC_ORA; disegnaOra(s, 0, 6, false, true); assert(s.icone & IC_AM); });
  f("Data", [](Schermo &s) { disegnaData(s, 16, 12); });
  f("Temperatura", [](Schermo &s) { disegnaTemp(s, 26, true); });
  f("Fahrenheit 100+", [](Schermo &s) { disegnaTemp(s, 40, false); });
  f("Sotto zero", [](Schermo &s) { disegnaTemp(s, -12.4f, true); });
  for (int i = 0; i < 7; i++) f(nomeMeteo((Meteo)i), [i](Schermo &s) { disegnaMeteo(s, (Meteo)i, i == 5 ? -3 : 14 + i, true); });
  f("Occhi", [](Schermo &s) { disegnaFaccia(s, F_OCCHI, 0); }); f("Spirale", [](Schermo &s) { disegnaFaccia(s, F_SPIRALE, 0); });
  f("Cuore", [](Schermo &s) { disegnaFaccia(s, F_CUORE, 0); }); f("Felice", [](Schermo &s) { disegnaFaccia(s, F_FELICE, 0); });
  f("Testo AEGKM", [](Schermo &s) { disegnaTesto(s, "AEGKM", 1); }); f("Testo RSWXZ", [](Schermo &s) { disegnaTesto(s, "RSWXZ", 1); });
  f("Testo 02468", [](Schermo &s) { disegnaTesto(s, "02468", 1); }); f("Testo 13579", [](Schermo &s) { disegnaTesto(s, "13579", 1); }); f("Testo BCDFH", [](Schermo &s) { disegnaTesto(s, "BCDFH", 1); });
  f("Testo ILNOP", [](Schermo &s) { disegnaTesto(s, "ILNOP", 1); }); f("Testo QTUVY", [](Schermo &s) { disegnaTesto(s, "QTUVY", 1); });
  f("*Ora, 12h", [](Schermo &s) { s.icone = iconeBase({3, 0, true, false, false}, true) | IC_ORA; disegnaOra(s, 21, 54, false, true); });
  f("*Temperatura", [](Schermo &s) { s.icone = iconeBase({1, 0, true, false, false}, true); disegnaTemp(s, 21.4f, true); });
  f("*Meteo", [](Schermo &s) { s.icone = iconeBase({1, 0, true, false, false}, true); disegnaMeteo(s, M_PIOGGIA, 14, true); });
  f("*Suona la sveglia 2", [](Schermo &s) { s.icone = iconeBase({2, 2, true, false, false}, true); disegnaFaccia(s, F_OCCHI, 0); });
  f("*Rimandata", [](Schermo &s) { s.icone = iconeBase({2, 0, true, false, true}, true) | IC_ORA; disegnaOra(s, 7, 2, true, true); });
  f("*A pile, 24h", [](Schermo &s) { s.icone = iconeBase({1, 0, false, false, false}, true) | IC_ORA; disegnaOra(s, 23, 10, true, true); });
  f("dP-1", [](Schermo &s) { quattro(s, "dP-1"); });
}
