# Hardware — current state

Living document. Update whenever wiring, components or pin config change.
Pin config in code: [`yoRadio/myoptions.h`](../yoRadio/myoptions.h) · build config: [`platformio.ini`](../platformio.ini)

_Last updated: 2026-12-06_

## Components

| # | Part | Details | Status |
|---|------|---------|--------|
| 1 | **ESP32-S3-DevKitC-1 v1.1** | Module **ESP32-S3-WROOM-2 N32R16V**: 32 MB octal flash + 16 MB octal PSRAM, both 1.8 V. RGB LED (WS2812) on GPIO38. | in use |
| 2 | **Adafruit PCM5102 I2S DAC** (#6250) | 112 dB SNR, VIN 3.3–5 V, 3.3 V logic, **line-level out only** (≥1 kΩ load, no headphones), 3.5 mm jack + Lout/G/Rout pads. Output is ground-centred (not AC-coupled). | wiring planned |
| 3 | **1.28" round TFT, GC9A01** (AliExpress, silkscreen "1.28\"TFT VER1.0") | 240×240 IPS, 4-wire SPI (write-only, no MISO), onboard LDO (U3), VCC 3.3–5 V, 3.3 V logic. Backlight always on (no BL pin). R8 = pull-down on CS; silkscreen says CS/RST may be left open (we connect them). | wired, not yet flashed |

## Wiring

### ESP32-S3 ↔ PCM5102

| DAC pin | ESP32-S3 | Header pos | Notes |
|---------|----------|-----------|-------|
| VIN  | 3V3    | J1-1  | |
| GND  | GND    | J1-22 (or J3-1) | |
| BCK  | GPIO4  | J1-4  | `I2S_BCLK` |
| WSEL | GPIO5  | J1-5  | `I2S_LRC` |
| DIN  | GPIO6  | J1-6  | `I2S_DOUT` |
| MCK  | — | — | not needed (PCM5102 generates it from BCK) |
| FM   | — | — | open = I2S format (high = left-justified) |
| FIL  | — | — | open = normal filter |
| DE   | — | — | open = de-emphasis off |
| MU   | GPIO7  | J1-7  | `MUTE_PIN 7`, `MUTE_VAL LOW`: low while stopped (muted), high while playing |
| Lout/G/Rout or 3.5 mm | → powered speakers / amp line-in | — | |

```
 ESP32-S3-DevKitC-1 (J1, left header, USB at bottom)     Adafruit PCM5102
 J1-1  3V3  ───────────────────────────────────────────  VIN
 J1-4  GPIO4 ──────────────────────────────────────────  BCK
 J1-5  GPIO5 ──────────────────────────────────────────  WSEL
 J1-6  GPIO6 ──────────────────────────────────────────  DIN
 J1-7  GPIO7 ──────────────────────────────────────────  MU
 J1-22 GND  ───────────────────────────────────────────  GND
```

### ESP32-S3 ↔ GC9A01 display

| Display pin | ESP32-S3 | Header pos | Notes |
|-------------|----------|-----------|-------|
| VCC | 3V3    | J1-2  | |
| GND | GND    | J3-1 (or J1-22) | |
| SCL | GPIO12 | J1-18 | SPI clock, S3 default `SCK` |
| SDA | GPIO11 | J1-17 | SPI data, S3 default `MOSI` |
| DC  | GPIO9  | J1-15 | `TFT_DC 9` (data/command select) |
| CS  | GPIO10 | J1-16 | `TFT_CS 10` |
| RST | GPIO14 | J1-20 | `TFT_RST 14` |

```
 ESP32-S3-DevKitC-1 (J1)                                  GC9A01 1.28" round
 J1-2  3V3   ──────────────────────────────────────────  VCC
 J1-15 GPIO9  ─────────────────────────────────────────  DC
 J1-16 GPIO10 ─────────────────────────────────────────  CS
 J1-17 GPIO11 ─────────────────────────────────────────  SDA
 J1-18 GPIO12 ─────────────────────────────────────────  SCL
 J1-20 GPIO14 ─────────────────────────────────────────  RST
 J3-1  GND   ──────────────────────────────────────────  GND
```
Driver: yoRadio's built-in `DSP_GC9A01A` (`src/displays/displayGC9A01A.cpp`, layout in `src/displays/conf/displayGC9A01Aconf.h`), needs Adafruit GFX + BusIO (`lib_deps`). Keep jumper wires short (< ~15 cm). SPI runs at tens of MHz.

### PCM5102 pin reference (Adafruit #6250)

| Pin | Purpose | Our use |
|-----|---------|---------|
| VIN | Power in, 3.3–5 V. An onboard regulator makes clean 3.3 V from it | 3V3 |
| 3V | 3.3 V **output** from the onboard regulator (small loads, e.g. pulling a config pin high) | unused |
| GND | Ground for power and logic | GND |
| BCK | I2S bit clock: one pulse per data bit | GPIO4 |
| WSEL | I2S word select (LRCLK): picks the left or right channel for the current sample. Toggles at the sample rate | GPIO5 |
| DIN | I2S serial data: the audio samples, both channels on one wire | GPIO6 |
| MCK | Master/system clock. Optional: the PCM5102 makes it from BCK with an internal PLL | unused |
| MU | Soft mute: low = outputs forced to ground (silent), high = play | GPIO7 |
| FM | Format: low/open = I2S, high = left-justified | open (I2S) |
| FIL | Digital filter: low/open = normal FIR, high = low-latency IIR | open |
| DE | De-emphasis for 44.1 kHz material: high = on, low/open = off | open |
| Lout / Rout | Left and right line-level analog outputs (ground-centred, ≥1 kΩ load) | → amp later |
| G | Analog ground reference for Lout/Rout | → amp later |
| 3.5 mm jack | The same L/R line output on a stereo jack | speakers / amp |

### USB
Use the **UART** USB-C port (CP210x bridge, GPIO43/44) for flashing and the serial monitor. The other port is native USB (GPIO19/20).

## GPIO allocation (ESP32-S3, this module)

| GPIO | Status | Reason |
|------|--------|--------|
| 4, 5, 6 | **used** | I2S → PCM5102 |
| 7 | **used** | PCM5102 MU (mute) |
| 35, 36, 37 | **reserved** | octal flash/PSRAM (WROOM-2), not usable |
| 47, 48 | avoid | 1.8 V domain on R16V module, not 3.3 V-safe |
| 19, 20 | avoid | native USB D-/D+ |
| 43, 44 | avoid | UART0 TX/RX (flash + serial monitor) |
| 38 | onboard | RGB LED (v1.1). yoRadio LED disabled in myoptions.h |
| 0, 3, 45, 46 | avoid | strapping pins (boot mode / VDD_SPI / JTAG) |
| 9, 10, 11, 12, 14 | **used** | GC9A01 display: DC, CS, MOSI, SCK, RST |
| 13 | **reserved** | default SPI MISO, claimed by `SPI.begin()`. Display doesn't use it |
| 1, 2, 8, 15–18, 21, 39–42 | free | |
| 26–34 | n/a | not broken out / used internally |

## Power
- Board powered over USB (UART port). The DAC and the display take power from the board's 3V3 pins.
- Don't feed 5V/3V3 pins while USB is plugged in (Espressif: power sources are mutually exclusive).

## Build / flash (PlatformIO)

`platformio.ini` env `esp32s3`: board `esp32-s3-devkitc-1`, `espressif32@6.9.0` (Arduino core 2.0.x), `memory_type = opi_opi`, `-DBOARD_HAS_PSRAM`, flash used as **16 MB** (`default_16MB.csv`, 6.25 MB app ×2 for OTA, SPIFFS for the web UI).

Shortcut: `./flash.sh` (web UI + firmware + monitor). Also `fw`, `fs`, `build`, `monitor`, `erase`. The board shows up as `/dev/cu.usbserial-*` (CP2102N). Close any open serial monitor before flashing.

Presets, written into the SPIFFS image by `./flash.sh` / `./flash.sh fs`:
- Wi-Fi: `.env` (gitignored; copy from `.env.example`), written to `/data/wifi.csv`.
- Stations: `stations.csv` (name⇥url⇥volume-offset), written to `/data/playlist.csv`.
- ⚠ `fs` overwrites the device's playlist and Wi-Fi. Make station changes in `stations.csv`, not in the web UI. `fw` leaves them alone.

```sh
pio run                 # build
pio run -t uploadfs     # upload web UI (yoRadio/data) to SPIFFS
pio run -t upload       # upload firmware
pio device monitor      # serial @115200
```
First boot: join Wi-Fi `yoRadioAP` (password `12345987`), open http://192.168.4.1, set Wi-Fi, add stations.

## Status log

| Date | What | Result |
|------|------|--------|
| 2026-11-29 | Chose pins, created myoptions.h + platformio.ini | `pio run` and `pio run -t buildfs` succeed (flash 20 %, RAM 20 %) |
| 2026-11-29 | MU wired to GPIO7, `MUTE_PIN 7` / `MUTE_VAL LOW` added | not yet flashed |
| 2026-11-29 | Flashed, played a station via DAC → Marshall speakers (line in) | ✅ works. Sound reported as "flat / little bass", under investigation |
| 2026-11-29 | stations.csv switched to the best streams found (SRG AAC-LC 192k, streambase MP3 192k, Zürisee MP3 256k). Added Flashback FM | ✅ flashed, sounds much better |
| 2026-11-29 | Added Radio Paradise FLAC (Ogg FLAC 44.1 kHz/16 bit, ~1 Mbit/s) as a lossless test | not yet flashed. Watch for stutter (buffer / `changeMaxBlockSize`) |
| 2026-11-29 | Added 9 techno/EDM stations (MP3 192–320k, all checked with ffprobe) → 26 stations | not yet flashed |
| 2026-12-06 | GC9A01 round display wired (GPIO9–12, 14). `DSP_MODEL DSP_GC9A01A` + `TFT_*` pins set, Adafruit GFX/BusIO added to `lib_deps` | `pio run` succeeds (flash 21 %, RAM 19.8 %). Not yet flashed |

## Open questions / TODO
- MU is driven by GPIO7 now, so whether the board pulls MU up on its own no longer matters.
- Use the full 32 MB of flash (needs a custom partition table and a check that Arduino handles >16 MB OPI).
- Display next steps: check that audio doesn't stutter with the display on (FLAC station), add custom graphics, and add a spectrum animation (tap `audio_process_extern`, FFT on core 0, audio stays on core 1).

## References
- [ESP32-S3-DevKitC-1 v1.1 user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [Adafruit PCM510x I2S DAC guide](https://learn.adafruit.com/adafruit-pcm510x-i2s-dac)
- [ESP32-S3 pin reference (FluidNC)](http://wiki.fluidnc.com/en/hardware/ESP32-S3_Pin_Reference)
