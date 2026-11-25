# Desk Timer for Mac

Menu bar app that sends the day's meetings to the timer, read from the Calendar app (so from every
synced calendar, Google included). The timer places them on its ring by itself and starts each
meeting's timer at the exact time, with nothing to enter by hand. The interface is in English,
French, Spanish, Portuguese, Chinese and Japanese, following the Mac's language.

Installation and pairing are described step by step in the [repository README](../../README.md#installation).

## Security

| Measure | Effect |
| --- | --- |
| X25519 pairing with a 6-digit code confirmed on the board | no secret travels over the network; nobody on it can step in between |
| Key in the Mac's keychain and in the board's NVS | one key per timer, never exported |
| Updates encrypted and authenticated with AES-256-GCM, timestamped | the board rejects a forged, modified or replayed update |
| The app sends, the board receives | nothing listens on the Mac |
| Minimal data | 24 letters (busy or free), the start and end time of each meeting, a count; no titles, names or attendees |
| Sandbox, hardened runtime, Developer ID signature | the app can only read the calendar and open outgoing connections |

Known limits: the board's settings page (`desktimer.local` in English) is open to anyone on the
same network, including the **Forget this Mac** button. Traffic is not HTTPS; the calendar does not
need it, being end-to-end encrypted, but the settings page travels unencrypted.

## Build

```sh
./scripts/build-mac-app.sh                       # build/desk_timer_mac/DeskTimer-1.0.dmg
VERSION=1.1 ./scripts/build-mac-app.sh
NOTARY_PROFILE=desk-timer ./scripts/build-mac-app.sh   # with Apple notarization
```

The script uses the first “Developer ID Application” certificate in the keychain; without one, it
signs the app for this Mac only. Without notarization, the app opens on the Mac that built it; to
distribute it, create the notarization profile once:

```sh
xcrun notarytool store-credentials desk-timer --apple-id <Apple ID> --team-id <team ID>
```

The password it asks for is an app-specific password, created at appleid.apple.com.

## Files

| File | Role |
| --- | --- |
| `Sources/DeskTimer/AppModel.swift` | sync, pairing, open at login |
| `Sources/DeskTimer/CalendarSource.swift` | calendar reading and calendar selection |
| `Sources/DeskTimer/DeviceNetwork.swift` | Bonjour discovery and requests to the board |
| `Sources/DeskTimer/Crypto.swift` | X25519, SHA-256 derivations and AES-GCM, identical to the firmware |
| `Sources/DeskTimer/Views.swift` | menu and settings window |
| `Resources/*.lproj` | translations |
| `Resources/Info.plist`, `DeskTimer.entitlements` | app description and sandbox entitlements |
| `Tools/make_icon.swift` | icon drawing |
