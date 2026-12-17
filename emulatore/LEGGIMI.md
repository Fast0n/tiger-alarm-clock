# Emulatore TigerClock
Esegue nel browser il firmware vero, con un ESP32 simulato intorno.

- **Online:** https://fast0n.github.io/tiger-alarm-clock/emulatore/pub/
- **Sul tuo PC:** `cd pub && python3 -m http.server 8000`, poi apri http://localhost:8000
- **Ricompilarlo** dopo una modifica al firmware: `pio run` dentro `../firmware` (scarica ArduinoJson), poi `bash compila.sh && python3 assembla.py`. Serve Emscripten.
- **Prove:** `node prova.js`

Non simula contrasto dell'LCD, posizione reale dei contatti, consumi e volume del buzzer. Meteo, Wi-Fi e sito dell'account sono finti.
