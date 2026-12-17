#!/bin/bash
# Ricompila l'emulatore dal firmware vero. Serve emscripten e un primo "pio run" (per ArduinoJson).
cd "$(dirname "$0")"
em++ -std=c++17 -O2 -Ifinti -I../firmware/include -I../firmware/.pio/libdeps/tigerclock/ArduinoJson/src -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0 -DARDUINOJSON_ENABLE_PROGMEM=0 -fno-exceptions emu.cpp --js-library lib.js -sMODULARIZE -sEXPORT_NAME=Scheda -sSINGLE_FILE -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8 -o scheda.js
