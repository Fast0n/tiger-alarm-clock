<div align="center">

# ⏰ TigerClock

**A new brain for the Flying Tiger pixel alarm clock.**<br>
Same case, same screen, same buttons. Inside: an ESP32-S3, USB-C, Wi-Fi and firmware you can change.

[![License](https://img.shields.io/github/license/Fast0n/tiger-alarm-clock?style=flat-square)](LICENSE)
![Version](https://img.shields.io/badge/version-0.1-0277bd?style=flat-square)
![Status](https://img.shields.io/badge/status-prototype-e65100?style=flat-square)
[![Donate](https://img.shields.io/badge/Donate-PayPal-blue?style=flat-square)](https://paypal.me/fast0n)

### [▶ Try it in your browser](https://fast0n.github.io/tiger-alarm-clock/emulatore/pub/)

<a href="https://fast0n.github.io/tiger-alarm-clock/emulatore/pub/"><img src="documenti/emulatore.png" width="760" alt="TigerClock emulator: the clock showing the time, with its four buttons"></a>

*No hardware needed: this is the real firmware, compiled for the browser.*

</div>

> [!WARNING]
> **This board has never been built.** Its dimensions come from photos. Print the [1:1 template](scheda/Dima_1a1_da_stampare.pdf) and check it against your board before ordering.

## What it does

- **Sets itself:** time from the internet, daylight saving included
- **Two alarms** with a 5-minute snooze on the top button
- **Weather and room temperature** next to time and date
- **Faces, animations and scrolling messages** on the 21×13 pixel screen
- **Web page on the clock** for alarms, brightness, city, messages and firmware updates
- **USB-C or 3 AAA batteries**, kept apart by two diodes. On batteries it sleeps and still wakes you up

<div align="center"><img src="documenti/schermate.png" width="760" alt="Six screens drawn by the firmware: time, temperature, weather, ringing, snoozed, on batteries"></div>

## Before and after

| Original board (BG7014) | TigerClock v0.1 (render) |
| :---: | :---: |
| <img src="img/board.png" width="360" alt="Original BG7014 board"> | <img src="scheda/TigerClock_v0.1_montata_retro.png" width="360" alt="TigerClock board, component side"> |
| Unmarked chip under a black blob | ESP32-S3, HT16C24A LCD driver, USB-C |

## Build your own

1. **Check the fit.** Print the [template](scheda/Dima_1a1_da_stampare.pdf) at 100%.
2. **Order the board.** Gerber, parts list and placement files for PCBWay are in [`scheda/`](scheda/LEGGIMI.md).
3. **Test before the batteries go in.** Follow the [check list](scheda/LEGGIMI.md#collaudo-prima-di-inserire-le-pile).
4. **Flash it** over USB-C:
   ```bash
   pip install esptool
   cd firmware
   esptool --chip esp32s3 write-flash 0x0 pronto/TigerClock_v0.1_completo.bin
   ```
5. **Connect and calibrate the screen** with the [user guide](documenti/GUIDA.md). The LCD pinout is unknown, so the clock's web page helps you map it once.

> [!CAUTION]
> Use only **non-rechargeable** AAA batteries, and never try to recharge them.

To change the firmware, open `firmware/` in [PlatformIO](https://platformio.org) and press *Upload*.

## What's in the repo

The documents are in Italian.

| Folder | Content |
| --- | --- |
| [`scheda/`](scheda/LEGGIMI.md) | [Schematic](scheda/Schema_elettrico.pdf), KiCad 7 files, Gerber, parts list, scripts that generate the board |
| [`firmware/`](firmware/LEGGIMI.md) | Source code and ready-to-flash files |
| [`emulatore/`](emulatore/LEGGIMI.md) | The browser emulator and its tests |
| [`documenti/`](documenti) | [User guide](documenti/GUIDA.md) and [datasheet](documenti/DATASHEET.md) |

## Help wanted

Do you own this clock? The most useful things are **caliper measurements** of the original board, the **LCD pinout**, and photos of the button strip. [Open an issue](https://github.com/Fast0n/tiger-alarm-clock/issues).

## About the original clock

<div align="center"><img src="img/clock_front.png" height="240" alt="Blue Flying Tiger alarm clock showing 12:27"> <img src="img/img-website-2.jpg" height="240" alt="Flying Tiger alarm clock showing a heart"> <img src="img/clock_side.png" height="240" alt="Blue Flying Tiger alarm clock, screen off"></div>

Sold by Flying Tiger Copenhagen, 10 × 9.8 × 8.7 cm, powered by 5 V or 3 AAA batteries.

<details>
<summary>Screen map and similar clocks</summary>

Original button functions (from the Japanese manual), kept in TigerClock:

| Button | Short press | Long press |
| --- | --- | --- |
| TIME | Display mode: dP-1 time → date → temperature, dP-2 time only | Set 12/24 h → hour → minute → year → month → day |
| ALARM | Alarm 1, press again for alarm 2 | Set hour → minute of that alarm |
| UP | Alarm 1 → alarm 2 → both → off. While setting: change value | – |
| DOWN | °C / °F. While setting: change value | – |
| Top bar | Screen on; while ringing: snooze 5 minutes | – |
| Vibration sensor | Screen on | – |

<img src="img/manual_jp.png" width="760" alt="Original Japanese quick guide of the buttons">

The LCD has 21×13 pixels plus 8 icons:

<img src="img/screen_resolution.png" width="420" alt="LCD grid with numbered rows and columns">

It looks closely related to the Xiaomi Youpin *Cute Expression* pixel alarm clock:

<img src="img/Xiaomi_Youpin_Clock.png" height="260" alt="Xiaomi Youpin pixel alarm clock"> <img src="img/Xiaomi_Youpin_Clock_1.png" height="260" alt="Comparison of the two Xiaomi Youpin versions">

[Product page screenshot](website_raw/website_raw.png)

</details>

---

[MIT License](LICENSE) © Massimiliano Montaleone. Independent project, not affiliated with Flying Tiger Copenhagen or Xiaomi. Weather by [Open-Meteo](https://open-meteo.com).
