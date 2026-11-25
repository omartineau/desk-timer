#!/usr/bin/env bash
# Compile le minuteur de bureau pour l'AMOLED 1.75C. Sans port, la carte n'est pas touchée.
#   ./scripts/build-desk-timer.sh                      compiler seulement
#   ./scripts/build-desk-timer.sh /dev/cu.usbmodemXXXX compiler puis flasher
set -euo pipefail

serial_port="${1:-}"
upload=()
if [[ -n "$serial_port" ]]; then upload=(--upload --port "$serial_port"); fi

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
config_file="$work_root/.context/arduino/config/arduino-cli.yaml"
libraries_dir="$work_root/.context/vendor-waveshare/examples/arduino/libraries"
output_dir="$work_root/build/desk_timer"
build_dir="$work_root/.context/build-cache/desk_timer"
sketch_dir="$work_root/firmware/desk_timer"
fqbn='esp32:esp32:esp32s3:FlashSize=32M,PSRAM=opi,FlashMode=qio,PartitionScheme=app5M_little24M_32MB,USBMode=hwcdc,CDCOnBoot=cdc'

if [[ ! -f "$config_file" || ! -d "$libraries_dir" ]]; then
  echo "Build environment missing. Run ./scripts/bootstrap.sh first." >&2
  exit 1
fi

# Les sons sont générés depuis la synthèse de la maquette ; ils ne sont pas versionnés.
if [[ ! -f "$sketch_dir/chimes.h" || "$work_root/tools/desk_timer_chimes.py" -nt "$sketch_dir/chimes.h" ]]; then
  python3 "$work_root/tools/desk_timer_chimes.py"
fi

# LVGL lit la configuration du minuteur, pas celle partagée des exemples Waveshare.
# Entre guillemets : arduino-cli découpe ces options sur les espaces, et un chemin de dépôt qui en
# contient serait coupé en deux.
lv_conf="\"-DLV_CONF_PATH=$sketch_dir/lv_conf.h\""

mkdir -p "$output_dir" "$build_dir"
arduino-cli compile \
  --config-file "$config_file" \
  --fqbn "$fqbn" \
  --libraries "$libraries_dir" \
  --build-property "compiler.c.extra_flags=$lv_conf" \
  --build-property "compiler.cpp.extra_flags=$lv_conf" \
  --build-path "$build_dir" \
  --export-binaries \
  --output-dir "$output_dir" \
  ${upload[@]+"${upload[@]}"} \
  "$sketch_dir"
if [[ -n "$serial_port" ]]; then
  echo "Timer flashed on $serial_port. Wi-Fi, settings and pairing are kept on the board."
fi
