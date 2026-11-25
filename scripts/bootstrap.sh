#!/usr/bin/env bash
# Prépare la compilation du firmware : Arduino-ESP32, bibliothèques Waveshare et WiFiManager,
# tous à des versions épinglées, dans .context/ (hors Git).
#   brew install arduino-cli
#   ./scripts/bootstrap.sh
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
arduino_root="$work_root/.context/arduino"
config_file="$arduino_root/config/arduino-cli.yaml"
vendor_dir="$work_root/.context/vendor-waveshare"
# Exemples et bibliothèques Waveshare de l'ESP32-S3-Touch-AMOLED-1.75C : écran CO5300, tactile
# CST9217, LVGL 8.4, codec ES8311.
vendor_commit="6d19f7e16fb9a3be219e9eed43ca9eb56c88d01c"

command -v arduino-cli >/dev/null || { echo "arduino-cli is required: brew install arduino-cli" >&2; exit 1; }

mkdir -p "$arduino_root/config" "$arduino_root/data" "$arduino_root/downloads" "$arduino_root/user"
if [[ ! -f "$config_file" ]]; then
  arduino-cli config init --overwrite --dest-dir "$arduino_root/config"
  arduino-cli config set --config-file "$config_file" directories.data "$arduino_root/data"
  arduino-cli config set --config-file "$config_file" directories.downloads "$arduino_root/downloads"
  arduino-cli config set --config-file "$config_file" directories.user "$arduino_root/user"
  arduino-cli config add --config-file "$config_file" board_manager.additional_urls \
    https://espressif.github.io/arduino-esp32/package_esp32_index.json
fi

arduino-cli core update-index --config-file "$config_file"
# Seule la colonne « Installed » compte : « Latest » peut afficher la même version sans qu'elle soit là.
if [[ "$(arduino-cli core list --config-file "$config_file" | awk '$1 == "esp32:esp32" { print $2 }')" != "3.3.11" ]]; then
  arduino-cli core install --config-file "$config_file" esp32:esp32@3.3.11
fi
if [[ "$(arduino-cli lib list --config-file "$config_file" | awk '$1 == "WiFiManager" { print $2 }')" != "2.0.17" ]]; then
  arduino-cli lib install --config-file "$config_file" WiFiManager@2.0.17
fi

if [[ ! -d "$vendor_dir/.git" ]]; then
  git init -q "$vendor_dir"
  git -C "$vendor_dir" remote add origin https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C.git
fi
if [[ "$(git -C "$vendor_dir" rev-parse HEAD 2>/dev/null || true)" != "$vendor_commit" ]]; then
  git -C "$vendor_dir" fetch -q --depth 1 origin "$vendor_commit"
  git -C "$vendor_dir" checkout -q --detach FETCH_HEAD
fi

echo "Environment ready. Build with: ./scripts/build-desk-timer.sh"
