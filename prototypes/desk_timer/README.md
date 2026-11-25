# Desk timer — mock-up

HTML mock-up of a new firmware for the round screen: a sector timer for work sequences, a morning
check-in and a silent reminder to switch to a standing desk. The resulting firmware is
[`firmware/desk_timer`](../../firmware/desk_timer/README.md).

Open `index.html` in a browser, no server needed. Only the Montserrat font is loaded from Google
Fonts; offline, the browser uses a similar font. The mock-up's interface is in French.

## What the mock-up shows

| Screen | Trigger | Role |
| --- | --- | --- |
| Check-in | set time, 9 am by default | “Are you in?”; “Not today” turns off the day's reminders |
| My day | after the check-in, or from the clock | ring of 24 half hours from 8 am to 8 pm, laid out like a watch face; tapping a slot cycles it from free to meeting to focus |
| Clock | idle | watch face without hour numerals: the day ring (meetings in yellow, focus in purple, elapsed time hatched), one identical tick per hour with only 9, 12, 15 and 18 written, an hour hand of your choice (yellow-tipped baton by default, thin, dauphine, counterweight, dot, beam), the next event in small type; a sunrise opens “My day”, a small timer opens the timer picker |
| Timer picker | “Timer” button | Pomodoro, deep work, one focus, sprint, or a free duration by dragging around the dial |
| Timer | start | coloured sector on a 60-minute dial that empties in the direction of a mechanical timer; different colours for focus and break, sequence bar at the bottom; at the end of a sequence or a meeting, the message shows for 5 seconds then disappears |
| Slot pomodoro | start of a focus slot in “My day” | started without confirmation, in 25 + 5 cycles that fill the slot (one hour gives two cycles); if the day is confirmed in the middle of a slot, it starts right away for the remaining time; can be turned off in the settings |
| Meeting timer | start of a meeting slot | yellow sector for the whole meeting, started automatically; replaces a running timer; its own end sound; can be turned off in the settings |
| Offer | on the hour, or on the hour and half hour | “Start a pomodoro?” if no timer is running and the slot is not a meeting; disappears by itself after 3 minutes |
| Stand up | computed each day | screen edge that pulses, blinks or spins, silently; during a timer, the dial stays visible |

## Stand-up reminder rule

Two windows, morning (9:30 to 11:00) and afternoon (14:30 to 16:00). In each, the reminder targets
the first meeting that starts on the hour or half hour; with no meeting, the end of the window. It
comes five minutes before, to leave time to raise the desk. It never comes during a meeting,
snoozes for 5 minutes and stops by itself after 20 minutes without an answer. All these values can
be changed in the “Réglages” (settings) tab.

## Sounds

Six sounds synthesized in the browser: Aube, Carillon, Kalimba, Goutte, Arpège and Vibraphone. The
“Sons” (sounds) tab plays them, assigns them to moments (start, end of focus, end of break, end of
sequence) and exports them as 22 kHz mono 16-bit WAV, ready to embed in flash.

## For the firmware

- **Board**: the mock-up simulates the LCD 1.85B (360 px) and the AMOLED 1.75C (466 px). Both have
  touch and a speaker. The AMOLED's true black suits a permanent black background better, but the
  static clock requires shifting the display slightly to avoid burn-in.
- **Time**: NTP sync over Wi-Fi at startup; the stand-up reminder depends on an accurate clock.
- **Settings**: the most frequent ones stay on screen (day, timer picker); the others can go
  through a small web page served by the board on the local network.
- **Rendering**: the sector dial, the ring and the buttons map to LVGL objects (`lv_arc`,
  `lv_canvas`, `lv_button`) and to the Montserrat font shipped with LVGL.
- **Calendar**: the day is entered by hand in the mock-up; on the board, the Mac app fills it in.
