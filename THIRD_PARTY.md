# Éléments tiers

Le reste du dépôt est sous licence MIT ([`LICENSE`](LICENSE)).

| Élément | Où | Licence | Texte |
| --- | --- | --- | --- |
| Pilote du codec ES8311 (© 2015-2022 Espressif Systems, via l'exemple Waveshare) | `firmware/desk_timer/es8311.*` | Apache 2.0, en-têtes conservés | [`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt) |
| Montserrat (© The Montserrat Project Authors), convertie pour LVGL | `firmware/desk_timer/font_*.c`, hors `_zh` et `_ja` | SIL Open Font License 1.1 | [`LICENSES/OFL-1.1-Montserrat.txt`](LICENSES/OFL-1.1-Montserrat.txt) |
| Noto Sans CJK (© 2014-2021 Adobe), réduite aux caractères affichés | `firmware/desk_timer/font_*_zh.c`, `font_*_ja.c` | SIL Open Font License 1.1 | [`LICENSES/OFL-1.1-NotoSansCJK.txt`](LICENSES/OFL-1.1-NotoSansCJK.txt) |
| Configuration LVGL (© LVGL Kft), adaptée de celle de Waveshare | `firmware/desk_timer/lv_conf.h` | MIT | [`LICENSES/MIT-LVGL.txt`](LICENSES/MIT-LVGL.txt) |

Les polices converties en tableaux C pour LVGL sont des versions modifiées au sens de l'OFL : elles
restent sous OFL et ne peuvent pas être vendues seules.

Les bibliothèques de compilation (Arduino-ESP32, LVGL, Arduino_GFX, SensorLib, WiFiManager) ne
sont pas copiées dans ce dépôt : `scripts/bootstrap.sh` les télécharge à des versions épinglées.
