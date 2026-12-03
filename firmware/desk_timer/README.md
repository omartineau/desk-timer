# Timer firmware — AMOLED 1.75C

Technical notes on the firmware. What the timer does and how to install it are described in the
[repository README](../../README.md).

Arduino-ESP32 3.3.11 and LVGL 8.4, for the Waveshare ESP32-S3-Touch-AMOLED-1.75C. A single
full-screen LVGL object is redrawn on demand: each screen is a function that draws arcs, discs,
lines and text in the mock-up's logical coordinates (360 × 360), scaled to the 466 × 466 panel.
Display and touch are rotated by 180° for a board standing with its USB port on top.

## Build and flash

```sh
./scripts/bootstrap.sh                               # once
./scripts/build-desk-timer.sh                        # build without touching the board
./scripts/flash-desk-timer.sh /dev/cu.usbmodemXXXX   # build, then flash
```

Flashing only rewrites the application: the saved Wi-Fi, settings and pairing stay in the board's
NVS.

## Files

| File | Role |
| --- | --- |
| `desk_timer.ino` | CO5300 display, LVGL, CST9217 touch, Key1 button, brightness |
| `ui.cpp` | day logic, timers, reminders and screen drawing |
| `net.cpp` | Wi-Fi portal, NTP time, Bonjour announcement, Mac app API, settings page |
| `pairing.cpp` | X25519 pairing and AES-256-GCM decryption of calendars (mbedTLS) |
| `audio.cpp`, `es8311.*` | ES8311 codec and sound playback; driver taken from the Waveshare example |
| `settings.cpp`, `config.h` | default settings and NVS storage |
| `i18n.cpp` | Spanish, Portuguese, Chinese and Japanese translations, looked up by the English text |
| `font_*.c` | Montserrat with Latin-1; `font_*_zh.c` and `font_*_ja.c`: Noto Sans CJK cut down to the characters on screen |
| `lv_conf.h` | LVGL configuration for the timer |
| `chimes.h` | sounds, generated at build time by `tools/desk_timer_chimes.py`, not versioned |

## Settings

Settings are stored in NVS as one versioned block. New fields are added at the end of `Settings`,
so a block saved by an older firmware still loads and the new fields keep their defaults. A small
field can land in the struct's trailing padding without changing its size: when adding one, bump
`kVersion` in `settings.cpp` and handle the previous version in `loadSettings`. The board
starts in English; a board whose saved block predates the language field stays in French, the
language it had then.

The time zone (`tz`) is a POSIX rule chosen on the settings page from the `kZones` list in
`net.cpp` (Paris by default). Each entry also lists IANA names: the page's script compares them with
the browser's zone and offers that zone when it differs from the board's. Only rules from the list
are accepted on save, and the new zone applies immediately.

## API for the Mac app

The board announces itself over Bonjour as `_desktimer._tcp`, with its identifier and pairing
state in the TXT record.

| Request | Role |
| --- | --- |
| `GET /api/info` | identifier, network name, paired or not |
| `POST /api/pair/start` | `{"pub", "name"}`: the Mac's X25519 public key; the board shows the code and answers with its own key |
| `POST /api/pair/status` | `{"pub"}`: `pending`, `accepted`, `rejected` or `none` |
| `POST /api/agenda` | base64 of nonce + ciphertext + tag; 401 if the key does not match, 409 if the message is stale or for another day |

Derivations, identical in the app (`Crypto.swift`):

```
secret = X25519(own private key, peer public key)
key    = SHA-256("desk-timer key v1"  || secret || Mac pub || board pub)
code   = SHA-256("desk-timer code v1" || secret || Mac pub || board pub)[0..4] mod 1 000 000
update = AES-256-GCM, 12-byte nonce, associated data "desk-timer agenda v1"
```

The plaintext is `{"date","slots","meetings","events","ts"}`: 24 letters for the half hours from
8 am to 8 pm (`m` busy, `.` free), which colour the ring; the exact meetings, in minutes since
midnight (`"660-720,720-780"`), which start each timer at the right minute and keep back-to-back
meetings apart; the number of meetings; and a timestamp in milliseconds. Without `meetings` (older
app), the board treats each yellow block on the ring as a single meeting. The board rejects a
timestamp older than the last one accepted or more than ten minutes away from its own clock.

## Translations and fonts

Every string goes through `L("français", "English")`, and `i18n.cpp` provides the four other
languages. After a change:

```sh
python3 tools/desk_timer_i18n.py     # untranslated strings
./tools/desk_timer_fonts.sh          # regenerated fonts, CJK characters included
```

LVGL 8's built-in fonts stop at ASCII: Montserrat is converted with Latin-1, which also covers
Spanish and Portuguese. Chinese and Japanese have their own fonts, limited to the characters in the
strings, which fall back to Montserrat for Latin letters and digits. The sounds are the mock-up's
synthesis rewritten in Python: same notes, same envelopes.

## Simulator

`./scripts/simulate-desk-timer.sh [folder] [en|fr|es|pt|zh|ja]` builds `ui.cpp` and LVGL for the
Mac, plays a typical day and saves one PNG per step. It also produces the screenshots
(`desk-timer-screenshots.sh`) and the demo video (`desk-timer-video.sh`, whose captions are in
`tools/desk_timer_sim/video.cpp`). The anti burn-in shift is turned off there so images stay
stable.

## Responsiveness and diagnostics

- Touch is read by a separate task (core 0, every 10 ms) that asks the controller for the finger
  position. The CST9217 only signals a touch with a short pulse on INT: testing that pin missed
  short taps. Events go through a queue, so none is lost while the screen is drawing.
- A button lights up as soon as it is pressed (light veil and an outline in the focus colour); the
  action runs on release, and is cancelled if the finger leaves the area.
- The USB log never blocks (`Serial.setTxTimeoutMs(0)`). Without it, a board plugged into a Mac
  that does not read the port waited up to 2 s on every line written.
- A running timer only redraws its centre and the moving edge of the sector each second: about
  22 ms, against 110 to 170 ms for a full screen.

Commands sent on the serial port (115,200 baud): `i` watch face, `d` my day, `p` timer picker,
`r` pomodoro, `m` timer menu, `s` stand-up reminder, `v` duration of each refresh.

## To check on the board

- smooth drawing during animations (pulse, comet);
- actual speaker volume and no background hiss.
