#!/usr/bin/env bash
# Compile l'écran du minuteur pour le Mac et enregistre une image par étape d'une journée type.
#   ./scripts/simulate-desk-timer.sh [dossier de sortie] [en|fr|es|pt|zh|ja]
#   ./scripts/simulate-desk-timer.sh --video dossier       vidéo de démonstration (voir desk-timer-video.sh)
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
lvgl="$work_root/.context/vendor-waveshare/examples/arduino/libraries/lvgl"
sketch="$work_root/firmware/desk_timer"
sim="$work_root/tools/desk_timer_sim"
build="$work_root/.context/desk_timer_sim"
# En mode --video, le premier argument n'est pas un dossier d'images.
if [[ "${1:-}" == "--video" ]]; then out="$build/images"; else out="${1:-$build/images}"; fi

if [[ ! -d "$lvgl" ]]; then
  echo "LVGL missing. Run ./scripts/bootstrap.sh first." >&2
  exit 1
fi
[[ -f "$sketch/chimes.h" ]] || python3 "$work_root/tools/desk_timer_chimes.py"

mkdir -p "$build/obj" "$out"
flags=(-O1 -DLV_CONF_PATH="$sketch/lv_conf.h" -I"$sim" -I"$lvgl/src" -I"$lvgl" -I"$sketch" -w)

# LVGL n'est compilé qu'une fois.
if [[ ! -f "$build/liblvgl.a" ]]; then
  objs=()
  while IFS= read -r -d '' src; do
    obj="$build/obj/$(echo "${src#$lvgl/}" | tr '/' '_').o"
    clang -c "${flags[@]}" "$src" -o "$obj"
    objs+=("$obj")
  done < <(find "$lvgl/src" -name '*.c' -not -path '*/demos/*' -print0)
  ar rcs "$build/liblvgl.a" "${objs[@]}"
fi

# Polices de la vidéo (légendes en 1080p), générées une fois hors du firmware.
fonts="$build/fonts"
mkdir -p "$fonts"
video_font() { # nom fichier-ttf taille
  [[ -f "$fonts/video_$1.c" ]] && return
  mkdir -p "$work_root/.context/fonts"
  [[ -f "$work_root/.context/fonts/$2" ]] || curl -sfL -o "$work_root/.context/fonts/$2" \
    "https://raw.githubusercontent.com/JulietaUla/Montserrat/master/fonts/ttf/$2"
  npx -y lv_font_conv@1.5.2 --bpp 4 --size "$3" --format lvgl --font "$work_root/.context/fonts/$2" \
    -r 0x20-0x7E,0xA0-0xFF --lv-include lvgl.h -o "$fonts/video_$1.c"
}
video_font sb64 Montserrat-SemiBold.ttf 64
video_font m34 Montserrat-Medium.ttf 34
video_font sb28 Montserrat-SemiBold.ttf 28

for font in "$sketch"/font_*.c "$fonts"/video_*.c; do
  clang -c "${flags[@]}" "$font" -o "$build/obj/$(basename "${font%.c}").o"
done
clang++ -std=c++17 "${flags[@]}" "$sim/sim.cpp" "$sim/video.cpp" "$sketch/ui.cpp" "$sketch/i18n.cpp" "$sim/settings.cpp" \
  "$build"/obj/font_*.o "$build"/obj/video_*.o "$build/liblvgl.a" -lz -o "$build/sim"
if [[ "${1:-}" == "--video" ]]; then
  "$build/sim" --video "$2"
else
  "$build/sim" "$out" "${2:-en}"
fi
