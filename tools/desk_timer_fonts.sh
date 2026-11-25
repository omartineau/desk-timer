#!/usr/bin/env bash
# Génère les polices LVGL du minuteur de bureau : Montserrat avec le Latin-1 (accents français,
# espagnols et portugais), puis Noto Sans pour le chinois et le japonais. Les polices intégrées à
# LVGL 8 s'arrêtent à l'ASCII. Les fichiers produits sont versionnés pour que la compilation ne
# dépende ni du réseau ni de Node.
#
# Les polices chinoises et japonaises ne gardent que les caractères des textes de l'écran, tirés de
# firmware/desk_timer/i18n.cpp : relancer ce script après y avoir changé une traduction.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
src="$work_root/.context/fonts"
out="$work_root/firmware/desk_timer"
range="0x20-0x7E,0xA0-0xFF"

mkdir -p "$src"
[[ -f "$src/Montserrat-Medium.ttf" ]] || curl -sfL -o "$src/Montserrat-Medium.ttf" \
  https://raw.githubusercontent.com/JulietaUla/Montserrat/master/fonts/ttf/Montserrat-Medium.ttf
[[ -f "$src/Montserrat-SemiBold.ttf" ]] || curl -sfL -o "$src/Montserrat-SemiBold.ttf" \
  https://raw.githubusercontent.com/JulietaUla/Montserrat/master/fonts/ttf/Montserrat-SemiBold.ttf
[[ -f "$src/Montserrat-Light.ttf" ]] || curl -sfL -o "$src/Montserrat-Light.ttf" \
  https://raw.githubusercontent.com/JulietaUla/Montserrat/master/fonts/ttf/Montserrat-Light.ttf

gen() { # nom fichier-ttf taille [plage]
  npx -y lv_font_conv@1.5.2 --bpp 4 --size "$3" --format lvgl --font "$src/$2" -r "${4:-$range}" \
    --lv-include lvgl.h -o "$out/font_$1.c"
  # Ne pas garder le chemin local de la machine dans l'en-tête généré.
  sed -i '' "s#$work_root/##g" "$out/font_$1.c"
}
gen m14 Montserrat-Medium.ttf 14
gen m16 Montserrat-Medium.ttf 16
gen m18 Montserrat-Medium.ttf 18
gen m24 Montserrat-Medium.ttf 24
gen m30 Montserrat-Medium.ttf 30
gen sb20 Montserrat-SemiBold.ttf 20
gen sb24 Montserrat-SemiBold.ttf 24
gen sb30 Montserrat-SemiBold.ttf 30
gen sb40 Montserrat-SemiBold.ttf 40
gen sb50 Montserrat-SemiBold.ttf 50
gen l84 Montserrat-Light.ttf 84 "0x20,0x30-0x3A"  # heure du cadran : chiffres et deux-points

# Chinois simplifié et japonais : Noto Sans CJK, Medium face à Montserrat Medium, Bold face à
# SemiBold (le trait CJK paraît plus fin à graisse égale). Chaque police renvoie à sa Montserrat
# pour le latin et les chiffres. L'heure (l84) et les minutes du sélecteur (sb40) restent en chiffres.
noto=https://github.com/notofonts/noto-cjk/raw/main/Sans/SubsetOTF
for region in SC JP; do
  for weight in Medium Bold; do
    [[ -f "$src/NotoSans$region-$weight.otf" ]] || curl -sfL -o "$src/NotoSans$region-$weight.otf" \
      "$noto/$region/NotoSans$region-$weight.otf"
  done
done
python3 "$work_root/tools/desk_timer_i18n.py"
gen_cjk() { # nom langue région graisse taille
  local name="font_$1_$2" symbols
  symbols="$(python3 "$work_root/tools/desk_timer_i18n.py" glyphs "$2")"
  npx -y lv_font_conv@1.5.2 --bpp 4 --size "$5" --format lvgl --font "$src/NotoSans$3-$4.otf" \
    --symbols "$symbols" --lv-include lvgl.h -o "$out/$name.c"
  sed -i '' "s#$work_root/##g" "$out/$name.c"
  # Repli sur Montserrat pour tout caractère absent : latin, chiffres, ponctuation.
  perl -0pi -e "s#(/\*-+\n \*  PUBLIC FONT)#LV_FONT_DECLARE(font_$1);\n\n\$1#; s#\.dsc = &font_dsc( *)(/\*[^\n]*)#.dsc = &font_dsc,\$1\$2\n    .fallback = &font_$1, /*Montserrat pour le reste*/#" \
    "$out/$name.c"
}
for lang in zh ja; do
  region=$([[ $lang == zh ]] && echo SC || echo JP)
  gen_cjk m14 $lang $region Medium 14
  gen_cjk m16 $lang $region Medium 16
  gen_cjk m18 $lang $region Medium 18
  gen_cjk m24 $lang $region Medium 24
  gen_cjk m30 $lang $region Medium 30
  gen_cjk sb20 $lang $region Bold 20
  gen_cjk sb24 $lang $region Bold 24
  gen_cjk sb30 $lang $region Bold 30
  gen_cjk sb50 $lang $region Bold 50
done
echo "Polices écrites dans $out"
