# Desk Timer

**English** · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt.md) · [中文](README.zh.md) · [日本語](README.ja.md)

A round desk timer that sits next to your screen. It shows your day like a watch face, starts
pomodoros and meeting timers on its own, and silently reminds you to stand up before your next
meeting. A small, optional Mac app sends it the meetings from your calendar.

<img src="docs/desk_timer/en/scene.png" alt="The round timer on a desk, next to a Mac showing today's calendar">

The timer is an off-the-shelf development board, with nothing to solder and no case to build: the
**Waveshare ESP32-S3-Touch-AMOLED-1.75C**, an **ESP32-S3** microcontroller with Wi-Fi, a 1.75-inch
round AMOLED touch screen and a speaker. You flash it over USB and stand it next to your screen,
USB port on top.

<img src="docs/desk_timer/en/watch.png" width="280" alt="Watch face: the ring shows the day from 8 am to 8 pm">

The ring covers the day from 8 am to 8 pm, laid out like a 12-hour watch face: meetings in yellow,
focus slots in purple, elapsed time hatched. The time is in the middle with the next event just
below; the red dots mark the stand-up reminders.

The project has two parts:

- **the timer firmware**, for the Waveshare ESP32-S3-Touch-AMOLED-1.75C board;
- **Desk Timer for Mac**, a menu bar app that reads your calendar and sends it, encrypted, to the
  timer.

To build your own: [step-by-step installation](#installation).

## A day with the timer

| | | |
| --- | --- | --- |
| <img src="docs/desk_timer/en/checkin.png" width="220"> | <img src="docs/desk_timer/en/day.png" width="220"> | <img src="docs/desk_timer/en/pomodoro.png" width="220"> |
| **Morning.** At 9 am it asks whether you are in. *Not today* turns off the day's reminders. | **My day.** Tapping a half hour cycles it from free to meeting to focus. | **Focus slot.** A 25 + 5 pomodoro starts on its own and fills the slot. |
| <img src="docs/desk_timer/en/meeting.png" width="220"> | <img src="docs/desk_timer/en/stand.png" width="220"> | <img src="docs/desk_timer/en/stand_timer.png" width="220"> |
| **Meeting.** A yellow timer runs for the whole meeting. | **Stand up.** A few minutes before a meeting, the edge of the screen pulses. No sound. | **During a timer**, only the edge pulses; tap the screen to answer. |
| <img src="docs/desk_timer/en/picker.png" width="220"> | <img src="docs/desk_timer/en/prompt.png" width="220"> | <img src="docs/desk_timer/en/done.png" width="220"> |
| **Pick a timer.** The arrows switch presets; dragging around the dial sets any duration. | **On the hour**, it offers a pomodoro if nothing is running. | **Done.** A soft chime, the message for five seconds, then the watch face. |

Sounds are soft and only come with timers; the stand-up reminder stays silent. In the evening, once
the day is over (8 pm by default), the screen goes to sleep: the time in grey under a crescent
moon, lower brightness, and anything left open closes. A tap wakes the watch face for two minutes;
in the morning (7 am by default) it comes back on its own. The whole drawing shifts by two pixels
every five minutes to protect the AMOLED screen.

## The Mac app, optional

Without it, you mark your meetings on the timer by hand every morning. With it, there is nothing to
enter: the app reads your Mac's calendar and places the day's meetings on the ring automatically.
Each meeting then starts its yellow timer at the exact time, back-to-back meetings stay separate,
and the stand-up reminder follows your real calendar. The app sends the calendar again as soon as a
meeting is added, moved or cancelled.

| | Without the Mac app | With the Mac app |
| --- | --- | --- |
| Meetings on the ring | marked by hand every morning in **My day** | read from your calendars, updated on every change |
| Yellow timer and stand-up reminder before a meeting | yes, from the slots you entered | yes, at the exact calendar time |
| Pomodoro, focus slots, morning check-in, sounds | yes | yes |
| What you need | Wi-Fi, for the time | Wi-Fi, and a Mac on the same network |

The app reads macOS's Calendar app: every calendar synced there counts, including several Google
or Exchange calendars.

## Installation

Steps 1 to 5 are enough for a standalone timer; step 6 adds the Mac app. The first time, most of
the wait is downloading the build tools.

### What you need

| | |
| --- | --- |
| The board | **Waveshare ESP32-S3-Touch-AMOLED-1.75C**, sold by Waveshare and its resellers. ESP32-S3 microcontroller with Wi-Fi, 466 × 466 round AMOLED touch screen, speaker, 32 MB flash, 8 MB PSRAM ([manufacturer's repository](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C)). Make sure you get the **1.75C** version. |
| A USB-C cable | one that carries data, not a charge-only cable. It is used to flash the board, then to power it. |
| A USB charger | any one, to power the board on your desk. A port on your Mac works too. |
| A Mac | macOS 14 or later, Apple Silicon or Intel, to build and flash. The scripts have not been tried on Linux. |
| 2.4 GHz Wi-Fi | the ESP32-S3 cannot see 5 GHz networks. Enterprise networks with personal logins (WPA2-Enterprise) or a sign-in page will not work. |
| Disk space | about 8 GB for the ESP32 build tools, downloaded once. |

### 1. Prepare the Mac

Install Apple's command line tools (Git, Python, Swift), then [Homebrew](https://brew.sh) if you
do not have it yet, and `arduino-cli`:

```sh
xcode-select --install
brew install arduino-cli
```

Get the code and prepare the build. `bootstrap.sh` downloads Arduino's ESP32 support, Waveshare's
libraries and WiFiManager, at pinned versions; it touches nothing outside the project folder.

```sh
git clone https://github.com/omartineau/desk-timer.git
cd desk-timer
./scripts/bootstrap.sh
```

### 2. Set the time zone

The board is set to Paris time, and this cannot be changed from its web page yet. Anywhere else,
edit `tz` in [`firmware/desk_timer/config.h`](firmware/desk_timer/config.h) before flashing, in
POSIX format. To fix it later, edit the same line and flash again.

| Place | `tz` value |
| --- | --- |
| Paris, Brussels, Geneva (default) | `CET-1CEST,M3.5.0,M10.5.0/3` |
| London, Lisbon | `GMT0BST,M3.5.0/1,M10.5.0` |
| Montreal, New York | `EST5EDT,M3.2.0,M11.1.0` |
| Los Angeles | `PST8PDT,M3.2.0,M11.1.0` |
| Tokyo | `JST-9` |
| Shanghai | `CST-8` |

### 3. Flash the board

Plug the board into the Mac with the USB-C cable, then:

```sh
./scripts/flash-desk-timer.sh
```

The script finds the board on its own when only one is plugged in; otherwise, give it the port,
listed by `ls /dev/cu.usbmodem*`. The first build takes a few minutes. The script ends with
“Minuteur flashé sur …” and the board restarts.

### 4. Connect the board to Wi-Fi

<img src="docs/desk_timer/fr/wifi.png" width="200" align="right" alt="Wi-Fi setup screen, in French on first start">

On first start the board speaks French; you will switch it to English in step 5.

1. The board shows **Wi-Fi à configurer** (“set up Wi-Fi”) and a network name, `Minuteur-XXXX`.
2. On your phone, join that network; it has no password.
3. The setup page opens on its own (otherwise, open `http://192.168.4.1` in the browser). Tap
   **Configure WiFi**, pick your network, enter its password, then **Save**.
4. The board shows **Connexion au Wi-Fi** (“connecting”), then **Mise à l'heure** (“setting the
   time”), then the watch face.

The board remembers this network. If one day it does not answer within 20 seconds at startup, the
board opens the `Minuteur-XXXX` network again so you can pick another one.

### 5. Place and set up the timer

Stand it **USB port on top**, as the display is rotated for that, and plug it into a USB charger.
It has no battery-backed clock: at every start it gets the time again over Wi-Fi.

From a computer or phone on the same Wi-Fi, open **http://minuteur.local/**. The first setting on
that page is the language: choose **English** and save. This page also sets the name in the
morning greeting and its time, the stand-up reminder windows, pomodoro durations, colours, digital
time or watch hand, day and night brightness, sounds and volume. Six languages: English, French,
Spanish, Portuguese, Chinese and Japanese.

The board's network name follows its language: `desktimer.local` in English, Chinese and Japanese,
`minuteur.local` in French, `temporizador.local` in Spanish and Portuguese. Once switched to
English, the page is at **http://desktimer.local/**.

The next morning at 9 am, the timer asks whether you are in: that starts its day.

### 6. Install the Mac app (optional)

Build the app on the Mac that has your calendars:

```sh
./scripts/build-mac-app.sh          # build/desk_timer_mac/DeskTimer-1.0.dmg
```

Without an Apple Developer ID certificate, the app is signed for this Mac only, which is enough for
your own use. To hand it to others, see [`apps/desk_timer_mac/README.md`](apps/desk_timer_mac/README.md).

1. Open the disk image, drag **Desk Timer** to Applications and open it. A round icon appears in
   the menu bar; the app has no Dock icon.
2. macOS asks for access to your calendar, then to the local network: allow both.
3. From the icon's menu, open **Settings…**. The timer shows up there if it is on the same Wi-Fi.
   Click **Pair** next to it.

   <img src="docs/desk_timer/en/pair.png" width="200" align="right" alt="Pairing screen on the timer">

4. The Mac and the board each show a 6-digit code. If they match, tap **Pair** on the board. The
   Mac confirms: “Paired. Your meetings now appear on the timer.”
5. Still in the settings, tick the calendars that count (birthdays and holidays are unticked by
   default) and **Open at login**.

The icon's menu then shows “Synced at …”. The app follows the Mac's language, among the timer's
six languages.

## Updating

```sh
git pull
./scripts/bootstrap.sh               # reinstalls nothing if the versions have not changed
./scripts/flash-desk-timer.sh
./scripts/build-mac-app.sh           # if you use the Mac app
```

Flashing only rewrites the program: Wi-Fi, settings and pairing stay on the board. For the app,
replace the old one in Applications with the new one. Update the board and the app together: an
app older than the board, or the other way round, still works but merges back-to-back meetings.

## Troubleshooting

| What you see | What to do |
| --- | --- |
| Flashing says “Port ambigu ou absent” (no or several ports) | Try another cable: many only charge. With several boards plugged in, give the port: `./scripts/flash-desk-timer.sh /dev/cu.usbmodem…`. |
| Your network is not in the list | The board only sees 2.4 GHz. On a router that shares one name across both bands, the network still shows up. |
| The board stays on **Mise à l'heure** / **Setting the time** | The network blocks internet time (NTP). Try another network, for example your phone's hotspot. |
| The time is off by one or more hours | The time zone is wrong: see step 2, then flash again. |
| `desktimer.local` does not open | Check the board's language, the name depends on it. Otherwise, open the board's IP address, listed among the devices on your router. |
| The app says “No timer found on this network” | The Mac and the board must be on the same Wi-Fi; guest networks often isolate devices. Also check that Desk Timer is allowed in System Settings → Privacy & Security → Local Network. |
| The app asks you to “Pair the timer again” | The board forgot this Mac (**Forget this Mac** button on its web page). Pair again as in step 6. |
| The app says “The timer's clock and this Mac's clock disagree.” | The board's time zone is not the Mac's: see step 2. |
| A meeting does not show up | Check that its calendar is ticked in the app. All-day events, events marked *free*, declined invitations and anything outside 8 am to 8 pm do not count. |

## Security

| Measure | Effect |
| --- | --- |
| Pairing by X25519 key exchange, 6-digit code confirmed on the board | no secret travels over the network; nobody on it can step in between |
| Key stored in the Mac's keychain and in the board's memory | one key per timer, never exported |
| Updates encrypted and authenticated with AES-256-GCM, timestamped | the board rejects a forged, modified or replayed update |
| The app sends, the board receives | nothing listens on the Mac |
| Minimal data | start and end times of the day's meetings; no titles, names or attendees |
| macOS sandbox, hardened runtime, Developer ID signature | the app can only read the calendar and open outgoing connections |

Only meetings that make you busy count: not all-day events, events marked *free*, or declined
invitations.

Known limits: the board's settings page is open to anyone on the same Wi-Fi, including the
**Forget this Mac** button, and it travels unencrypted.

## Buttons

The **Key1** button always does the obvious action of the current screen:

| Screen | Key1 |
| --- | --- |
| Watch face | opens the timer picker |
| Timer picker | starts the timer shown |
| Running timer | opens or closes its menu (pause, next phase, stop) |
| Morning check-in | answers yes |
| My day | confirms the day |
| Timer offer | starts it |
| Stand-up reminder | marks it done, even over a timer |
| Pairing | confirms pairing |
| Night sleep | wakes the watch face |

Key2 is not used: it is wired to power management, and a long press turns the board off. On the
watch face, the **sunrise** opens *My day* and the **small timer** opens the timer picker.

## For developers

The technical documentation of each part is in French.

### Repository layout

| Folder | Contents |
| --- | --- |
| [`firmware/desk_timer/`](firmware/desk_timer/README.md) | Arduino-ESP32 and LVGL 8 firmware: display, day, timers, network, pairing, translations, fonts |
| [`apps/desk_timer_mac/`](apps/desk_timer_mac/README.md) | SwiftUI Mac app |
| [`prototypes/desk_timer/`](prototypes/desk_timer/README.md) | HTML mock-up of the screen, used to design the interface |
| `tools/` | sounds, fonts, translation check, screen simulator, README illustration |
| `scripts/` | tool setup, build, flash, screenshots, video, Mac app |
| `docs/desk_timer/` | screenshots and README illustration in the six languages |

### Working without the board

```sh
./scripts/simulate-desk-timer.sh                 # a typical day, one image per step
./scripts/desk-timer-screenshots.sh              # screenshots and illustrations in docs/, six languages
./scripts/desk-timer-video.sh                    # demo video in English, 1920 × 1080
python3 tools/desk_timer_i18n.py                 # untranslated strings
```

The simulator builds the firmware's screen code and LVGL for the Mac, with the same fonts, and
saves what the board would display.

## License

The code in this repository is under the [MIT](LICENSE) license. It includes a few components under
their own licenses (audio driver, fonts, LVGL configuration): see [`THIRD_PARTY.md`](THIRD_PARTY.md)
and the [`LICENSES/`](LICENSES/) folder.
