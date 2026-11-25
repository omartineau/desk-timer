#!/usr/bin/env bash
# Construit l'app Mac « Desk Timer » : bundle universel signé, puis image disque à installer.
#   ./scripts/build-mac-app.sh                 build/desk_timer_mac/DeskTimer-<version>.dmg
# Variables facultatives :
#   VERSION=1.1                 numéro de version affiché
#   BUNDLE_ID=…                 identifiant de l'app (défaut app.desktimer.mac)
#   SIGN_IDENTITY="Developer ID Application: …"   certificat ; défaut : le premier Developer ID
#   NOTARY_PROFILE=nom          profil notarytool : soumet l'image à Apple et y agrafe le ticket
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
src="$work_root/apps/desk_timer_mac"
out="$work_root/build/desk_timer_mac"
tmp="$work_root/.context/desk_timer_mac"
version="${VERSION:-1.0}"
build_number="$(git -C "$work_root" rev-list --count HEAD)"
bundle_id="${BUNDLE_ID:-app.desktimer.mac}"
app="$out/Desk Timer.app"

rm -rf "$app" "$tmp"
mkdir -p "$out" "$tmp" "$app/Contents/MacOS" "$app/Contents/Resources"

# 1. Exécutable universel (Apple Silicon et Intel).
swift build -c release --package-path "$src" --arch arm64 --arch x86_64 >/dev/null
bin_dir="$(swift build -c release --package-path "$src" --arch arm64 --arch x86_64 --show-bin-path)"
install -m 0755 "$bin_dir/DeskTimer" "$app/Contents/MacOS/DeskTimer"

# 2. Description, traductions et icône.
sed -e "s/__VERSION__/$version/" -e "s/__BUILD__/$build_number/" -e "s/__BUNDLE_ID__/$bundle_id/" \
  "$src/Resources/Info.plist" > "$app/Contents/Info.plist"
cp -R "$src/Resources/"*.lproj "$app/Contents/Resources/"
swift "$src/Tools/make_icon.swift" "$tmp/icon.png"
iconset="$tmp/AppIcon.iconset"
mkdir -p "$iconset"
for s in 16 32 128 256 512; do
  sips -z $s $s "$tmp/icon.png" --out "$iconset/icon_${s}x${s}.png" >/dev/null
  sips -z $((s * 2)) $((s * 2)) "$tmp/icon.png" --out "$iconset/icon_${s}x${s}@2x.png" >/dev/null
done
iconutil -c icns "$iconset" -o "$app/Contents/Resources/AppIcon.icns"

# 3. Signature : runtime durci, bac à sable, horodatage Apple.
identity="${SIGN_IDENTITY:-$(security find-identity -v -p codesigning | sed -n 's/.*"\(Developer ID Application: .*\)"/\1/p' | head -1)}"
if [[ -z "$identity" ]]; then
  echo "Aucun certificat Developer ID : signature locale seulement (l'app ne s'ouvrira que sur ce Mac)." >&2
  identity="-"
  timestamp=()
else
  timestamp=(--timestamp)
fi
codesign --force --options runtime ${timestamp[@]+"${timestamp[@]}"} \
  --entitlements "$src/Resources/DeskTimer.entitlements" --sign "$identity" "$app"
codesign --verify --strict "$app"

# 4. Image disque : l'app et un raccourci vers Applications, à glisser.
dmg="$out/DeskTimer-$version.dmg"
stage="$tmp/dmg"
mkdir -p "$stage"
cp -R "$app" "$stage/"
ln -s /Applications "$stage/Applications"
rm -f "$dmg"
hdiutil create -volname "Desk Timer" -srcfolder "$stage" -ov -format UDZO "$dmg" >/dev/null
[[ "$identity" != "-" ]] && codesign --force --timestamp --sign "$identity" "$dmg"

# 5. Notarisation Apple, si un profil notarytool est fourni.
if [[ -n "${NOTARY_PROFILE:-}" ]]; then
  xcrun notarytool submit "$dmg" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$dmg"
fi
echo "App : $app"
echo "Image disque : $dmg"
