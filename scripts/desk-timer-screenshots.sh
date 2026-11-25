#!/usr/bin/env bash
# Produit les copies d'écran de la documentation du minuteur dans les six langues de l'écran,
# depuis le simulateur. Vignettes de 320 px et illustration du README dans docs/desk_timer/<langue>/.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
shots=(watch checkin day pomodoro meeting stand stand_timer picker prompt done wifi pair)

for lang in fr en es pt zh ja; do
  raw="$work_root/.context/desk_timer_sim/images-$lang"
  out="$work_root/docs/desk_timer/$lang"
  rm -rf "$raw"
  "$script_dir/simulate-desk-timer.sh" "$raw" "$lang" >/dev/null
  mkdir -p "$out"
  for shot in "${shots[@]}"; do
    sips -Z 320 "$raw/$shot.png" --out "$out/$shot.png" >/dev/null
  done
  # Illustration du README : le minuteur sur un bureau, avec le cadran de la langue.
  swift "$work_root/tools/desk_timer_scene.swift" "$out/watch.png" "$out/scene.png" >/dev/null
  echo "$lang : ${#shots[@]} images et l'illustration dans $out"
done
