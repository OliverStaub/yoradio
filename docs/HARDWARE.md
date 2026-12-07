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

## Custom views (`yoRadio/src/visual/`)

Our own screens replace yoRadio's player page when `VISUAL_PLAYER true` (myoptions.h). VOL, playlist, dialogs and the screensaver still use yoRadio's pages and return to our view afterwards.

```
core 1 (audio)                         core 0 (DspTask, prio 2)
decode ─► AudioTap ─► ring buffer ─► Spectrum (FFT) ─► ViewManager ─► View ─► Canvas ─► SPI
         (never blocks)              (esp-dsp, log bands)  (fps cap)     (BarsView)
```

| File | Role |
|------|------|
| `visualconfig.h` | Every tunable (fps, FFT size, band count, colors, canvas area). Each value can be overridden in `myoptions.h` |
| `AudioTap.cpp` | Implements the audio lib's weak hook `audio_process_extern`: mono → ring buffer. No locks. It overwrites the oldest samples |
| `Spectrum.cpp` | Hann window → FFT → log-spaced bands → dB → 0..1. Auto gain keeps the average loudness at `VIS_TARGET_LEVEL` (the tap is before the volume, so the volume setting doesn't matter) |
| `View.h` | The interface for a screen: `begin(area)`, `update(bands, n, dt)`, `draw(canvas)` |
| `BarsView.cpp` | Turquoise towers. Tips are thrown off on hard hits and fall back under gravity. Physics is in `BarsConfig`. View `bars` |
| `LineView.cpp` | Smooth line bumping up with the bands, options in `LineConfig` (amplitude, mirror, roundMask, taper, blur, smoothing). Views `wave` (flowing: spring-damper points, wide blur, soft-limited peaks, Siri-style edge fade), `free` (two lines, bar-like dynamics, ends free) and `free1` (same, one line). Options in `LineConfig` |
| `ViewManager.cpp` | Registers the views, `show(i)` / `next()`, auto-switches every `VISUAL_CYCLE_S` s (0 = off), throttles the fps, pushes the canvas, logs `[visual] view -> ..` and `fps=.. ms/frame=..` |
| `VisualWidget.h` | Adapter that plugs the manager into yoRadio's Page/Widget loop |

**Try looks on the computer:** `tools/visualizer-lab.html` is a browser twin of the screen. It runs the same chain (bands → auto gain → physics), has sliders for every setting, and has an export with `myoptions.h` defines plus a `BarsConfig`/`LineConfig`. Open it from disk to analyse a live radio stream (Flashback FM allows it via CORS). In the hosted version the sandbox blocks outside audio.
**Add a view:** subclass `visual::View`, create a static instance and `add()` it in `ViewManager::begin()`. Switch views with `visual::views.show(i)` or `next()` (for the knob later).
**Audio stays first:** decoding runs alone on core 1. If the stats log shows slow frames or audio stutters, lower `VISUAL_FPS` or `VIS_FFT_SIZE` in `myoptions.h`.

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
| 2026-12-06 | Custom view module `src/visual/` (FFT spectrum bars, turquoise, flying tips) replaces the player page (`VISUAL_PLAYER true`) | ✅ flashed, works. Towers ran too high |
| 2026-12-06 | Auto gain now targets the average loudness (middle of the screen). Added solid `bars` view and `line` view. Views cycle every 60 s | `pio run` succeeds (flash 21.4 %, RAM 25 %). Not yet flashed |
| 2026-12-06 | Calmer: slower rise/fall, tips thrown only on big jumps with a 4 s cooldown per tower. Bars use the whole disk (each tower spans the circle's chord). Line: single line, fill below, full width. Views pick their own canvas area (`View::area()`) | `pio run` succeeds (flash 21.4 %, RAM 25.4 %). Not yet flashed. Full-screen push ≈ 23 ms at 40 MHz SPI, check the fps log |
| 2026-12-06 | Removed `blocks` view. `line` calmer (slower smoothing, neighbour blur, smaller travel). The earlier line is back as `wave`. Cycle: bars → line → wave | `pio run` succeeds. Not yet flashed |
| 2026-12-06 | Views: bars → wave (first line version, exact original area) → single (one calm line) → line (calm line + fill). Cycle 20 s. Colors shifted to blue-turquoise (`VIS_*_COLOR`, fill colors now configurable too) | `pio run` succeeds. Not yet flashed |
| 2026-12-06 | Lighter blue palette (`#7FD0FF` line/bars). `wave` (favourite) now full width: no end taper, amplitude limited only by the round glass (`roundMask`) | `pio run` succeeds. Not yet flashed |
| 2026-12-06 | Removed `single` and `line` (fill) views. Line views now move like the bars: bigger (95 px) and slower (rise τ 0.06 s, linear fall 0.4/s, neighbour blur). New `free` view = `wave` without pinned ends. Cycle: bars → wave → free | `pio run` succeeds. Not yet flashed |
| 2026-12-06 | `wave` reworked for flow (spring per point, 2× blur, gamma 0.8 + soft limit, edge fade instead of pinned ends). New `free1` (single free line). Display SPI raised to 80 MHz (`VIS_SPI_HZ`) | ✅ flashed. Measured 40 MHz: ~21 fps, 38 ms/frame (SPI push is the bottleneck, not the CPU). 80 MHz: 25–28 fps, 26–30 ms/frame. Check the picture for glitches |
| 2026-12-07 | `wave` set to the look tuned in the visualizer lab: green #96D35F / #CCE8B5 (per-view colors), spring 1.4 Hz, y 117, swing 105, edge fade + round mask | `pio run` succeeds. Not yet flashed (board was not connected) |
| 2026-12-07 | `wave` spring 1.8 Hz, `VIS_AGC_SPEED 0.016` (myoptions.h). `wave` is now the only registered view (others kept in code) | ✅ flashed, ~28 fps |
| 2026-12-07 | `wave`: only the two line colors changed to oscilloscope phosphor green (#A8FFB4 line, #39E26A mirror). Motion, blur, background unchanged | ✅ flashed |

## Open questions / TODO
- MU is driven by GPIO7 now, so whether the board pulls MU up on its own no longer matters.
- Use the full 32 MB of flash (needs a custom partition table and a check that Arduino handles >16 MB OPI).
- Display next steps: check that audio doesn't stutter with the display on (FLAC station), add custom graphics, and add a spectrum animation (tap `audio_process_extern`, FFT on core 0, audio stays on core 1).

## References
- [ESP32-S3-DevKitC-1 v1.1 user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [Adafruit PCM510x I2S DAC guide](https://learn.adafruit.com/adafruit-pcm510x-i2s-dac)
- [ESP32-S3 pin reference (FluidNC)](http://wiki.fluidnc.com/en/hardware/ESP32-S3_Pin_Reference)
