#!/usr/bin/env bash
# Vidéo de démonstration du minuteur, en anglais, 1920 × 1080, avec les sons de la carte, et son
# aperçu animé sans son pour les README (GitHub n'y lit pas les vidéos du dépôt).
#   ./scripts/desk-timer-video.sh [fichier.mp4]       défaut : docs/desk_timer/en/demo.mp4
# Le vrai code d'écran joue une journée type dans le simulateur ; ffmpeg assemble image et son.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work_root="$(cd "$script_dir/.." && pwd)"
work="$work_root/.context/desk_timer_video"
final="${1:-$work_root/docs/desk_timer/en/demo.mp4}"
preview="${final%.*}.gif"

command -v ffmpeg >/dev/null || { echo "ffmpeg is required: brew install ffmpeg" >&2; exit 1; }
rm -rf "$work"
mkdir -p "$work" "$(dirname "$final")"

"$script_dir/simulate-desk-timer.sh" --video "$work"
python3 "$work_root/tools/desk_timer_chimes.py" --out "$work/chimes.h" --wav "$work/wav" >/dev/null

# Piste son : chaque son posé à l'instant où la carte l'a joué.
python3 - "$work" <<'PY'
import struct, sys, wave
from pathlib import Path
work = Path(sys.argv[1])
names = ["aube", "carillon", "kalimba", "goutte", "arpege", "vibra"]
pcm = {}
for i, n in enumerate(names):
    with wave.open(str(work / "wav" / f"chime_{n}.wav")) as w:
        rate = w.getframerate()
        pcm[i] = struct.unpack(f"<{w.getnframes()}h", w.readframes(w.getnframes()))
events = [(float(t), int(i)) for t, i in (l.split() for l in (work / "chimes.txt").read_text().split("\n") if l.strip())]
length = int((max([t for t, _ in events] + [0]) + 4) * rate)
mix = [0.0] * length
for t, i in events:
    start = int(t * rate)
    for k, v in enumerate(pcm[i]):
        if start + k < length:
            mix[start + k] += v * 0.9
out = [max(-32768, min(32767, int(v))) for v in mix]
with wave.open(str(work / "track.wav"), "wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
    w.writeframes(struct.pack(f"<{len(out)}h", *out))
print(f"{len(events)} sons placés")
PY

ffmpeg -loglevel error -y -i "$work/video.mp4" -i "$work/track.wav" \
  -filter_complex "[1:a]apad[a]" -map 0:v -map "[a]" -c:v copy -c:a aac -b:a 160k -shortest \
  -movflags +faststart "$final"
# Aperçu : 720 px, 10 images/s, palette réduite ; environ 1,5 Mo.
ffmpeg -loglevel error -y -i "$final" -filter_complex \
  "fps=10,scale=720:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" \
  "$preview"
echo "Video: $final"
echo "Preview: $preview"
