#!/usr/bin/env bash
# Build/flash yoRadio to the ESP32-S3 via PlatformIO. See docs/HARDWARE.md.
#   ./flash.sh            build + upload web UI/wifi/stations + upload firmware + serial monitor
#   ./flash.sh fw         firmware only (+ monitor). Keeps wifi/stations on the device
#   ./flash.sh fs         web UI + wifi (.env) + stations (stations.csv). OVERWRITES device playlist/wifi
#   ./flash.sh build      compile only
#   ./flash.sh monitor    serial monitor only
#   ./flash.sh erase      wipe the whole flash (settings, wifi, playlist!)
set -euo pipefail
cd "$(dirname "$0")"

DATA=yoRadio/data/data   # ends up as /data/ on the device (gitignored)

port() {
  local p
  p=$(ls /dev/cu.usbserial-* /dev/cu.SLAB_USBtoUART* 2>/dev/null | head -n1 || true)
  if [[ -z "$p" ]]; then
    echo "No ESP32 found. Plug a data cable into the UART port." >&2
    exit 1
  fi
  echo "$p"
}

# wifi.csv: "ssid<TAB>password" per line, from WIFI_SSID/WIFI_PASS, WIFI2_*, WIFI3_* in .env
prepare_data() {
  if [[ -f .env ]]; then
    set -a; source .env; set +a
    : > "$DATA/wifi.csv"
    for pre in WIFI WIFI2 WIFI3; do
      local s="${pre}_SSID" p="${pre}_PASS"
      [[ -z "${!s:-}" ]] && continue
      printf '%s\t%s\n' "${!s}" "${!p:-}" >> "$DATA/wifi.csv"
    done
    echo "wifi.csv: $(wc -l < "$DATA/wifi.csv" | tr -d ' ') network(s) from .env"
  else
    echo "No .env found, no wifi preset (copy .env.example to .env)"
  fi
  if [[ -f stations.csv ]]; then
    cp stations.csv "$DATA/playlist.csv"
    echo "playlist.csv: $(wc -l < stations.csv | tr -d ' ') station(s) from stations.csv"
  fi
}

case "${1:-all}" in
  build)   pio run ;;
  fs)      prepare_data; pio run -t uploadfs --upload-port "$(port)" ;;
  fw)      P=$(port); pio run -t upload --upload-port "$P" && pio device monitor -p "$P" ;;
  monitor) pio device monitor -p "$(port)" ;;
  erase)   pio run -t erase --upload-port "$(port)" ;;
  all)     P=$(port)
           prepare_data
           pio run -t uploadfs --upload-port "$P"
           pio run -t upload   --upload-port "$P"
           pio device monitor -p "$P" ;;
  *)       sed -n '2,8p' "$0"; exit 1 ;;
esac
