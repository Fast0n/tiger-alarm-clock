// Piedinatura TigerClock e valori regolabili
#pragma once
#define VERSIONE "0.1"

#define PIN_SDA 9
#define PIN_SCL 10
#define PIN_LCD_EN 4     // 5 V del contrasto LCD
#define PIN_LUCE 16
#define PIN_BUZZER 17
#define PIN_TOCCO 21     // sensore di vibrazione verso GND
#define PIN_USB 18       // alto quando c'e' la USB
#define PIN_BATT 8       // tensione pile / 2
#define PIN_NTC 7
#define PIN_NTC_P 6      // alimenta il sensore solo durante la lettura

#define PIN_P1 {11, 12, 13, 14}   // connettore P1, fili 1-4: quale tasto sia su quali fili si abbina dalla pagina web

// Pulsante superiore (J3): un piedino tenuto basso, l'altro letto
#define PIN_SOPRA 2
#define PIN_SOPRA_COM 1

#define CLOUD_URL ""           // es. "https://tuonome.altervista.org": solo un sito tuo, riceve il segreto della scheda
#define SNOOZE_MIN 5
#define SUONA_MAX_S 120
#define LUNGO_MS 3000         // pressione lunga, come da libretto
#define SVEGLIO_PILE_MS 8000   // luce accesa dopo un tocco, a pile
#define SYNC_ORE 12            // a pile: ora e meteo ogni N ore
#define PILE_SCARICHE_MV 3450
