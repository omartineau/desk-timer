#!/usr/bin/env bash
# Compile et flashe le minuteur de bureau sur l'AMOLED 1.75C.
#   ./scripts/flash-desk-timer.sh [/dev/cu.usbmodemXXXX]
# Sans port, il est détecté s'il n'y a qu'une carte branchée.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
serial_port="${1:-}"
if [[ -z "$serial_port" ]]; then
  shopt -s nullglob
  serial_ports=(/dev/cu.usbmodem*)
  shopt -u nullglob
  if [[ ${#serial_ports[@]} -ne 1 ]]; then
    echo "No board found, or several. Pass the port to $0, e.g. /dev/cu.usbmodem1101." >&2
    exit 1
  fi
  serial_port="${serial_ports[0]}"
fi
exec "$script_dir/build-desk-timer.sh" "$serial_port"
