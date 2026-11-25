# Third-party components

The rest of the repository is under the MIT license ([`LICENSE`](LICENSE)).

| Component | Where | License | Text |
| --- | --- | --- | --- |
| ES8311 codec driver (© 2015-2022 Espressif Systems, via the Waveshare example) | `firmware/desk_timer/es8311.*` | Apache 2.0, headers kept | [`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt) |
| Montserrat (© The Montserrat Project Authors), converted for LVGL | `firmware/desk_timer/font_*.c`, except `_zh` and `_ja` | SIL Open Font License 1.1 | [`LICENSES/OFL-1.1-Montserrat.txt`](LICENSES/OFL-1.1-Montserrat.txt) |
| Noto Sans CJK (© 2014-2021 Adobe), cut down to the characters displayed | `firmware/desk_timer/font_*_zh.c`, `font_*_ja.c` | SIL Open Font License 1.1 | [`LICENSES/OFL-1.1-NotoSansCJK.txt`](LICENSES/OFL-1.1-NotoSansCJK.txt) |
| LVGL configuration (© LVGL Kft), adapted from Waveshare's | `firmware/desk_timer/lv_conf.h` | MIT | [`LICENSES/MIT-LVGL.txt`](LICENSES/MIT-LVGL.txt) |

The fonts converted to C arrays for LVGL are Modified Versions in the sense of the OFL: they remain
under the OFL and may not be sold by themselves.

The build libraries (Arduino-ESP32, LVGL, Arduino_GFX, SensorLib, WiFiManager) are not copied into
this repository: `scripts/bootstrap.sh` downloads them at pinned versions.
