# TigerClock v0.1 – firmware (ESP32-S3, PlatformIO + Arduino)

## Caricarlo
- Con PlatformIO (VS Code): apri questa cartella, collega la USB-C, premi *Upload*.
- Senza compilare: `pip install esptool`, poi `esptool --chip esp32s3 write-flash 0x0 pronto/TigerClock_v0.1_completo.bin`
- Se la porta non compare: tieni premuto BOOT, premi e lascia RESET, lascia BOOT.

## Prima accensione
1. Collega telefono o PC alla rete `TigerClock-XXXX`, password `tigerclock`, e apri http://192.168.4.1
2. In **Wi-Fi** inserisci la rete di casa (solo 2,4 GHz). Dopo il riavvio la pagina è su http://tigerclock.local; l'indirizzo è scritto anche sulla seriale (115200).
3. **Regola RV1** e cerca i COM: in *Calibrazione LCD* scorri i 56 contatti. Quelli che accendono tanti pixel insieme sono i COM (da 6 a 8).
4. Scollega tutto. Per ogni COM: taglia il suo ponticello e salda un filo dal suo foro a C0…C7.
5. Torna nella pagina, premi *Inizia* e tocca ogni volta il pixel che vedi acceso. Salva la mappa e scaricane una copia.

Finché l'LCD non è calibrato la pagina è aperta, perché il PIN non si potrebbe leggere. Dopo, l'accesso chiede un PIN di 4 cifre che compare sulla sveglia.

## Tasti
| Tasto | Breve | Lungo (3 s, come l'originale) |
|---|---|---|
| TIME | giro schermate (dP-1) o solo ora (dP-2) | regola 12/24 h, ora, minuti, anno, mese, giorno |
| ALARM | icona della sveglia 1, poi 2 (lampeggia) | mentre l'icona lampeggia: regola quella sveglia |
| UP | attiva: nessuna, 1, 2, entrambe | – |
| DOWN | °C / °F e temperatura | – |
| Sopra | accende lo schermo; **se suona, rimanda di 5 minuti** | codice per collegarla all'account |

Quando suona, ALARM la spegne; gli altri tasti sotto non fanno nulla. Un tocco sul case accende lo schermo.
**Alla prima accensione** apri la pagina, sezione *Tasti*, premi *Abbina* e poi TIME, ALARM, UP, DOWN in ordine: la sveglia impara quali fili chiude ogni tasto.

## Icone
| Icona | Accesa | Lampeggia |
|---|---|---|
| AM / PM | mattina / pomeriggio, solo in formato 12 ore | – |
| Orologio | si vede l'ora | ora non aggiornata da internet da 2 giorni |
| Sveglia 1 / 2 | sveglia attiva | sta suonando |
| Bluetooth | collegata al Wi-Fi | cerca la rete o aspetta la configurazione |
| Zzz | sveglia rimandata | – |
| Termometro | si vede la temperatura di casa | – |

## Numero di serie e account
Al primo avvio con il Wi-Fi acceso la sveglia crea un segreto casuale e lo scrive **per sempre nella eFuse** del chip (blocco USER_DATA). Da lì ricava il seriale `TC-XXXX-XXXX-XXXX`, che resta uguale anche dopo una cancellazione completa.
Nella pagina, sezione **Account**, scrivi l'indirizzo del tuo sito (`https://…`): compare un codice da inserire sul sito. L'indirizzo predefinito si cambia in `CLOUD_URL`, dentro `include/config.h`. Usa solo un sito tuo: riceve il segreto della scheda.
Vanno sul sito impostazioni, sveglie, calibrazione e abbinamento dei tasti. La password del Wi-Fi no.

## USB e pile
- **USB:** schermo e rete sempre attivi, meteo ogni 15 minuti.
- **Pile:** lo schermo si accende 8 secondi a ogni tocco, poi l'ESP32 dorme. Ora e meteo si aggiornano ogni 12 ore e 15 minuti prima della sveglia. Dopo un cambio pile cerca subito l'ora; se il Wi-Fi manca riprova ogni ora. La pagina web non è raggiungibile.

## Messaggi da altri programmi (base per gli addon)
    POST http://tigerclock.local/api/messaggio   intestazione X-Token: <token>   corpo {"testo":"CIAO"}
Il token è quello salvato dal browser dopo l'accesso (`localStorage.t`). Funziona solo con la USB collegata.

## Prove
`g++ -std=c++17 -Iinclude test/prova.cpp -o prova && ./prova` controlla sveglie (cambio ora compreso), tasti e disegna le schermate.
Meteo: Open-Meteo, gratuito per uso non commerciale.
