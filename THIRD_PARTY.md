# Éléments tiers

| Élément | Où | Licence |
| --- | --- | --- |
| Pilote du codec ES8311 (Espressif, via l'exemple Waveshare) | `firmware/desk_timer/es8311.*` | Apache 2.0, en-têtes conservés |
| Montserrat (Julieta Ulanovsky et contributeurs), convertie pour LVGL | `firmware/desk_timer/font_*.c`, hors `_zh` et `_ja` | SIL Open Font License 1.1 |
| Noto Sans CJK (Google, Adobe), réduite aux caractères affichés | `firmware/desk_timer/font_*_zh.c`, `font_*_ja.c` | SIL Open Font License 1.1 |
| Configuration LVGL, adaptée de celle de Waveshare | `firmware/desk_timer/lv_conf.h` | MIT (LVGL) |

Les bibliothèques de compilation (Arduino-ESP32, LVGL, Arduino_GFX, SensorLib, WiFiManager) ne
sont pas copiées dans ce dépôt : `scripts/bootstrap.sh` les télécharge à des versions épinglées.
