# TigerClock v0.1 – Datasheet

TigerClock è una scheda sostitutiva per la sveglia Flying Tiger (scheda originale BG7014). Riusa case, LCD, tasti e portabatterie, e aggiunge Wi-Fi, meteo e pagina web. **È un prototipo mai montato:** i valori qui sotto vengono dal progetto e dai datasheet dei componenti, non da misure.

![Retro della scheda con i componenti montati](../scheda/TigerClock_v0.1_montata_retro.png)

## Caratteristiche

| Voce | Valore |
| --- | --- |
| Microcontrollore | ESP32-S3-WROOM-1-N8, 8 MB di flash, Wi-Fi 2,4 GHz e Bluetooth LE |
| Schermo | LCD originale, 21 × 13 pixel più 8 icone |
| Driver LCD | HT16C24A, I2C, 8 COM × 56 uscite collegate |
| Alimentazione | USB-C 5 V oppure 3 pile AAA non ricaricabili |
| Comandi | 4 tasti sotto, 1 pulsante sopra, sensore di tocco |
| Suono | Buzzer passivo da 12 mm |
| Temperatura | NTC da 10 kΩ a bordo |
| Programmazione | USB-C diretta, senza convertitore |
| Dimensioni | 57,9 × 62,1 × 1,6 mm, 2 strati |
| Autore | Fast0n, [repository del progetto](https://github.com/Fast0n/tiger-alarm-clock) |

## Alimentazione

USB e pile arrivano alla scheda ciascuna attraverso un diodo Schottky SS34, quindi non si toccano mai. D1 sta sulla USB, D5 sulle pile.

| Parametro | Min | Tipico | Max | Note |
| --- | --- | --- | --- | --- |
| Tensione USB-C | 4,5 V | 5,0 V | 5,5 V | 5,1 kΩ su CC1 e CC2 |
| Tensione pile | 3,45 V | 4,5 V | 4,8 V | sotto 3,45 V compare PILE SCARICHE |
| Logica | – | 3,3 V | – | TLV75533, fino a 500 mA |
| Contrasto LCD | 0 V | da regolare | 5,0 V | REG71050 più trimmer RV1 |
| Consumo a riposo, a pile | – | circa 50 µA | – | stima di calcolo, da misurare |

**Le AAA non vanno mai ricaricate.** D5 blocca la corrente dalla USB; resta solo la piccola dispersione del diodo. Se la scheda vive sempre sotto USB, conviene togliere le pile.

Con le pile l’ESP32 dorme quasi sempre. Si sveglia con un tasto, un tocco, la USB, una sveglia o per aggiornare l’ora.

## Dati meccanici

Le misure sono ricavate da una foto, prendendo come scala il passo di 2,0 mm del connettore P1. **Vanno confermate con la dima stampata al 100% prima dell’ordine.**

Origine in alto a sinistra, guardando il lato LCD.

| Elemento | X (mm) | Y (mm) | Note |
| --- | --- | --- | --- |
| Contatti LCD, fila alta T1–T28 | da 5,6 a 54,2 | 7,8 | passo 1,8 mm |
| Contatti LCD, fila bassa B1–B28 | da 5,6 a 54,2 | 54,7 | passo 1,8 mm |
| USB-C | da 0,3 a 7,7 | 19,2 | tutta dentro il bordo |
| Pulsante superiore J3 | 29,1 | 1,0 e 3,1 | la testa sporge in alto |
| Buzzer BZ1 | 3,6 | 44,3 | diametro 12 mm, sporge a sinistra |
| Fori alti, 2,0 mm | 6,0 · 12,1 · 20,1 · 38,0 · 51,9 | 4,3 · 5,4 · 4,6 · 4,7 · 4,7 | non metallizzati |
| Fori bassi, 2,0 mm | 9,0 · 29,0 · 40,0 · 49,1 | 58,4 · 58,1 · 57,1 · 57,9 | non metallizzati |

I componenti stanno tutti sul retro. Il lato LCD resta libero per il pannello della retroilluminazione.

## Collegamenti

### Punti da saldare

| Sigla | Piedini | Cosa si collega |
| --- | --- | --- |
| BAT1 | + e − | portabatterie 3 × AAA originale, rosso e nero |
| LED | LED+ e LED− | pannello di retroilluminazione, rosso e nero |
| P1 | 1, 2, 3, 4 | piattina dei tasti TIME, ALARM, UP, DOWN |
| J3 | 1, 2, 3 | pulsante laterale superiore |
| SW1 | 2 | sensore di vibrazione |
| C0–C7 | 8 | fili verso i contatti COM dell’LCD |

### GPIO dell’ESP32-S3

| Funzione | GPIO | Dettagli |
| --- | --- | --- |
| I2C SDA, SCL | 9, 10 | pull-up da 4,7 kΩ, 400 kHz |
| Accensione 5 V LCD | 4 | attivo alto |
| Retroilluminazione | 16 | PWM, 56 Ω in serie |
| Buzzer | 17 | PWM |
| Tasti P1-1, 2, 3, 4 | 11, 12, 13, 14 | 330 Ω in serie; ogni tasto chiude una coppia di fili, svegliano dal sonno |
| Pulsante J3-1, 2, 3 | 2, 47, 1 | GPIO 1 tenuto basso, GPIO 2 letto |
| Sensore di tocco | 21 | verso GND |
| Presenza USB | 18 | 3,0 V con USB a 5 V |
| Tensione pile | 8 | partitore 1:2 da 470 kΩ |
| NTC: lettura, alimentazione | 7, 6 | alimentato solo durante la lettura |
| USB D−, D+ | 19, 20 | protezione USBLC6 |
| BOOT | 0 | pulsante SW3 |

## LCD e calibrazione

L’LCD ha 56 contatti e 281 elementi. Servono quindi almeno 6 COM, probabilmente 8; quali contatti siano non è noto e lo si scopre a scheda montata.

| Parametro | Valore |
| --- | --- |
| Indirizzo I2C | 0x3D |
| Pilotaggio | 1/8 duty, 1/4 bias, 80 Hz |
| Contatti T1–T28 | uscite SEG4–SEG31 |
| Contatti B1–B28 | uscite SEG70–SEG43 |

1. Alzare RV1 dal minimo finché si vede qualcosa.
2. Nella pagina web scorrere i 56 contatti: quelli che accendono tanti pixel insieme sono i COM.
3. Togliere tensione. Per ogni COM tagliare il ponticello e unire il suo foro a C0–C7 con un filo.
4. Abbinare i pixel: la sveglia ne accende uno, e lo si tocca nella griglia della pagina.
5. Salvare la mappa e scaricarne una copia. Una volta fatta, vale per tutte le schede uguali.

Il passo 2 sfrutta una differenza di tensione tra uscite, calcolata ma non ancora provata sull’LCD vero.

## Firmware v0.1

Il firmware riprende le funzioni dell’originale e aggiunge ora da internet, meteo, pagina web, messaggi e collegamento a un account. Il numero di serie TC-XXXX-XXXX-XXXX nasce da un segreto di 128 bit scritto una sola volta nella eFuse del chip. È scritto in Arduino con PlatformIO e occupa il 39% dello spazio disponibile.

![Schermate disegnate dal firmware](schermate.png)

| Tasto | Pressione breve | Pressione lunga |
| --- | --- | --- |
| TIME | giro di schermate (dP-1) o solo ora (dP-2) | regola formato, ora, minuti, anno, mese, giorno |
| ALARM | icona della sveglia 1, poi della 2 | mentre l’icona lampeggia: regola quella sveglia |
| UP | attiva nessuna, la 1, la 2 o entrambe | – |
| DOWN | °C o °F, e mostra la temperatura | – |
| Sopra | accende lo schermo; se suona, rimanda di 5 minuti | – |

| Funzione | Con USB | Con le pile |
| --- | --- | --- |
| Schermo | sempre acceso | 8 secondi a ogni tocco |
| Meteo | ogni 15 minuti | ogni 12 ore |
| Ora da internet | continua | ogni 12 ore, 15 minuti prima della sveglia e subito dopo un cambio pile |
| Pagina web | http://tigerclock.local | non raggiungibile |

| Icona | Accesa | Lampeggia |
| --- | --- | --- |
| AM, PM | mattina o pomeriggio, solo in formato 12 ore | – |
| Orologio | si vede l’ora | ora non aggiornata da 2 giorni |
| Sveglia 1, 2 | sveglia attiva | sta suonando |
| Bluetooth | collegata al Wi-Fi | cerca la rete o va configurata |
| Zzz | sveglia rimandata | – |
| Termometro | si vede la temperatura di casa | – |

La pagina web si apre con un PIN che compare sulla sveglia. Prima della calibrazione è aperta, perché il PIN non si potrebbe leggere.

Altri programmi possono mandare un testo scorrevole con `POST /api/messaggio`: è la base per addon come Spotify o Telegram. Il meteo arriva da [Open-Meteo](https://open-meteo.com/en/docs).

## Produzione e collaudo

La scheda si ordina già montata da PCBWay, con i componenti su un solo lato.

| Voce | Scelta |
| --- | --- |
| Strati, spessore, rame | 2, 1,6 mm, 1 oz |
| Pista e distanza minime | 0,15 mm |
| Foro minimo | 0,3 mm |
| Finitura | ENIG, necessaria per i contatti dell’LCD |
| Montaggio | chiavi in mano, lato Bottom, 53 pezzi |

Collaudo, **prima di inserire le pile**:

1. Collegare solo la USB-C: il PC deve vedere una porta seriale.
2. Mettere 1 kΩ tra BAT1 + e − e misurare. Sotto 0,3 V va bene; se si leggono volt, D5 è al contrario o guasto e le pile non vanno inserite.
3. Caricare il firmware.
4. Calibrare l’LCD.

## Componenti principali

| Sigla | Componente | Funzione |
| --- | --- | --- |
| U1 | ESP32-S3-WROOM-1-N8 | microcontrollore e Wi-Fi |
| U2 | HT16C24A-80LQFP | driver LCD |
| U5 | TLV75533PDBVR | regolatore 3,3 V |
| U6 | REG71050DDCR | 5 V per il contrasto LCD |
| U7 | USBLC6-2SC6 | protezione USB |
| D1, D5 | SS34 | separazione tra USB e pile |
| Q4, Q5 | AO3400A | retroilluminazione e buzzer |
| RV1 | TC33X-2-104E | contrasto LCD |

L’elenco completo è nella BOM del pacchetto.

## Da verificare

- [ ] Dima sovrapposta alla scheda originale
- [ ] Apertura del case allineata alla USB-C
- [ ] Disponibilità dell’HT16C24A-80LQFP: il 16/12/2026 era esaurito su [LCSC](https://www.lcsc.com/product-detail/C5444722.html)
- [ ] Quali due piedini di J3 si chiudono premendo il pulsante
- [ ] Quali due fili di P1 chiude ogni tasto: si abbinano dalla pagina web
- [ ] Autonomia reale con le pile
