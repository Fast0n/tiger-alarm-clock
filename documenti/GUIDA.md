# TigerClock – Guida all’uso

Come mettere in funzione la sveglia e usarla ogni giorno, con il firmware 0.1. La scheda vera non è ancora stata montata: i passaggi sono provati solo nell’emulatore.

## Prima accensione

Servono un cavo USB-C dati, un PC e un telefono. Lascia fuori le pile finché non hai fatto il collaudo descritto nel [datasheet](DATASHEET.md).

### Carica il firmware

1. Collega la sveglia al PC con la USB-C.
2. Installa lo strumento di caricamento: `pip install esptool`
3. Dalla cartella `firmware` lancia: `esptool --chip esp32s3 write-flash 0x0 pronto/TigerClock_v0.1_completo.bin`
4. Se la porta non compare, tieni premuto BOOT, premi e lascia RESET, poi lascia BOOT.

### Collegala al Wi-Fi

1. Dal telefono entra nella rete **TigerClock-XXXX**, password `tigerclock`.
2. Apri `http://192.168.4.1`.
3. Nella sezione **Wi-Fi** scrivi nome e password della rete di casa, solo a 2,4 GHz.
4. Premi **Collega e riavvia**.

### Calibra lo schermo

Lo schermo resta vuoto finché questo passaggio non è finito. Si fa una volta sola.

1. Alza il trimmer RV1 dal minimo finché si vede qualcosa.
2. In **Calibrazione LCD** scorri i 56 contatti e segna quelli che accendono tanti pixel insieme: sono i COM, da 6 a 8.
3. Scollega USB e pile. Per ogni COM taglia il suo ponticello e salda un filo dal suo foro a C0–C7.
4. Ricollega la USB, premi **Inizia** e tocca ogni volta nella griglia il pixel acceso sulla sveglia.
5. Premi **Salva la mappa**, poi **Scarica mappa** per tenerne una copia.

### Abbina i tasti

1. Nella sezione **Tasti** premi **Abbina**.
2. Premi i tasti in quest’ordine: TIME, ALARM, UP, DOWN. Lo schermo mostra quale premere.
3. Alla fine compare OK.

## Uso di ogni giorno

### Tasti

| Tasto | Pressione breve | Tenuto premuto |
| --- | --- | --- |
| TIME | dP-1: alterna ora, data, temperatura e meteo. dP-2: solo ora | regola formato, data e ora |
| ALARM | icona della sveglia 1, poi della 2 | mentre l’icona lampeggia: regola quella sveglia |
| UP | attiva a turno: la 1, la 2, entrambe, nessuna | – |
| DOWN | cambia tra °C e °F | – |
| Sopra | accende lo schermo; se suona, rimanda di 5 minuti | – |

### Regola una sveglia

1. Premi ALARM una volta per la sveglia 1, due volte per la 2.
2. Mentre l’icona della sveglia lampeggia, tieni premuto ALARM per circa 3 secondi, finché l’ora lampeggia.
3. Cambia l’ora con UP e DOWN, poi premi ALARM.
4. Cambia i minuti con UP e DOWN, poi premi ALARM: la sveglia è salvata e attiva.

### Quando suona

- **Pulsante sopra:** rimanda di 5 minuti.
- **ALARM:** la spegne.
- **Nessun tasto:** dopo 2 minuti si rimanda da sola di 5 minuti.

### Regola l’ora a mano

Con il Wi-Fi l’ora si imposta da sola. Senza Wi-Fi:

1. Tieni premuto TIME per circa 3 secondi, finché l’ora lampeggia.
2. Cambia il valore con UP e DOWN e passa al successivo con TIME: formato, ora, minuti, anno, mese, giorno.
3. Dopo il giorno premi ancora TIME per salvare. Se ti fermi per 15 secondi, l’ora non viene salvata.

### Icone

| Icona | Accesa | Lampeggia |
| --- | --- | --- |
| AM, PM | mattina o pomeriggio, solo in formato 12 ore | – |
| Orologio | si vede l’ora | ora non aggiornata da 2 giorni |
| Sveglia 1, 2 | sveglia attiva | sta suonando |
| Bluetooth | collegata al Wi-Fi | cerca la rete o va configurata |
| Zzz | sveglia rimandata | – |
| Termometro | si vede la temperatura di casa | – |

### USB e pile

**Usa solo 3 pile AAA non ricaricabili, e non ricaricarle mai.**

|  | Con USB-C | Con le pile |
| --- | --- | --- |
| Schermo | sempre acceso | 8 secondi a ogni tocco |
| Pagina web | attiva | spenta |
| Meteo | ogni 15 minuti | ogni 12 ore |
| Sveglie | funzionano | funzionano |

## Pagina web

La pagina funziona solo con la USB-C collegata.

1. Collega telefono o PC alla stessa rete di casa.
2. Apri `http://tigerclock.local`. Se non si apre, usa l’indirizzo IP che scorre sulla sveglia quando si collega.
3. Premi **Mostra il PIN**, leggi le 4 cifre sulla sveglia, scrivile e premi **Entra**.

Da qui regoli:

- **Sveglie:** orario e attivazione delle due sveglie.
- **Schermo:** formato 12 o 24 ore, °C o °F, schermate alternate, luminosità, correzione del sensore di temperatura.
- **Meteo:** città e fuso orario.
- **Messaggio:** un testo fino a 120 caratteri da mostrare sulla sveglia.
- **Wi-Fi:** un’altra rete.
- **Aggiornamento:** scegli `firmware/pronto/firmware.bin`, non il file che finisce in `_completo.bin`, e premi **Aggiorna**.

Per sveglie, schermo e meteo premi **Salva** alla fine.

## Account sul sito

Il sito non fa parte di questo repository: senza, la sveglia funziona lo stesso.

L’account salva in cloud impostazioni, sveglie e calibrazione, e ti fa regolare la sveglia anche fuori casa. Ogni sveglia ha un numero di serie suo e può stare in un solo account.

1. Entra nel sito con la tua email: arriva un codice, non serve una password.
2. Con la USB-C collegata, apri la pagina della sveglia. In **Account** scrivi l’indirizzo del sito e premi **Salva e mostra il codice**.
3. Scrivi sul sito il codice di 6 cifre che scorre sulla sveglia. Vale 10 minuti.
4. Per un codice nuovo tieni premuto il pulsante sopra.

Con la USB-C le modifiche arrivano entro un minuto. A pile possono servire 12 ore: se cambi una sveglia dal sito, controllala sull’orologio.

Per dare la sveglia a un’altra persona, prima scollegala dal tuo account. La password del Wi-Fi non viene mai mandata al sito.

## Se qualcosa non va

| Cosa vedi | Cosa fare |
| --- | --- |
| Schermo spento a pile | È normale dopo 8 secondi: tocca la sveglia |
| Schermo sempre vuoto | Collega la USB-C, regola RV1 e completa la calibrazione |
| `----` al posto dell’ora | Manca l’ora: controlla il Wi-Fi o regolala a mano. A pile riprova da sola ogni ora |
| PILE SCARICHE | Cambia le 3 pile |
| La pagina web non si apre | Controlla la USB-C e che il telefono sia sulla stessa rete |
| Hai cambiato router o password | Dopo circa 25 secondi ricompare la rete **TigerClock-XXXX**: ripeti “Collegala al Wi-Fi” |
| I tasti fanno la cosa sbagliata | Ripeti “Abbina i tasti” |
| La temperatura è troppo alta o bassa | Cambia la correzione del sensore nella pagina web |

Per provare senza la scheda c’è l’[emulatore](https://fast0n.github.io/tiger-alarm-clock/emulatore/pub/).
