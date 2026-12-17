# TigerClock v0.1 – scheda (sostituisce BG7014, Flying Tiger)

## Ordine su PCBWay
- PCB: 2 strati, 57,9 × 62,1 mm, 1,6 mm, rame 1 oz, piste/distanze minime 0,15 mm (6 mil), foro minimo 0,3 mm, finitura **ENIG (oro)**.
- Assemblaggio: "Turnkey", solo lato **Bottom**. Caricare `Gerber_TigerClock.zip`, `BOM_TigerClock.xlsx`, `Centroid_TigerClock.csv`, `Montaggio_lato_componenti.pdf`.
- Nota da incollare: *"LCD_T/B jumpers (JP_*) on the bottom side are intentionally bridged in copper and must stay exposed. Do not populate J3, P1, SW1, BAT1, LED pads, C0–C7 holes. Trim through-hole leads flush on the top side. D1 and D5 polarity is critical: cathode to net VSYS. Please confirm the rotation of all ICs and diodes before assembly."*

## Da riportare dalla scheda originale
| Punto | Cosa |
|---|---|
| BAT1 + / − | fili rosso / nero del portabatterie 3 × AAA |
| LED- / LED+ | fili nero / rosso della retroilluminazione |
| P1 (1,2,3,4) | piattina dei tasti, 4 fili nello stesso ordine dell'originale |
| J3 | pulsante laterale in alto |
| SW1 | sensore di vibrazione |
| BZ1 | buzzer: già in BOM, o quello originale |

## Collaudo, prima di inserire le pile
1. Collegare solo la USB-C: il PC deve vedere una porta seriale.
2. Mettere una resistenza da 1 kΩ tra BAT1 + e − e misurare: meno di 0,3 V. Se si leggono volt, D5 è al contrario o guasto: **non inserire le pile**.
3. Caricare il firmware (vedi [../firmware/LEGGIMI.md](../firmware/LEGGIMI.md)) e calibrare l'LCD.

## Schema e sorgenti
- [Schema_elettrico.pdf](Schema_elettrico.pdf) e `kicad/TigerClock.kicad_sch`: i punti con lo stesso nome sono collegati.
- `kicad/Collegamenti.csv`: elenco di tutti i collegamenti.
- `generatore/`: script Python che hanno creato la scheda. `schema.py` ricrea lo schema dalla scheda e controlla che i collegamenti coincidano.
