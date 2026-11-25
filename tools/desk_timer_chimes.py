#!/usr/bin/env python3
"""Synthétise les sons du minuteur de bureau et les écrit pour le firmware.

Reprise fidèle de la synthèse Web Audio de la maquette (`prototypes/desk_timer/index.html`) :
mêmes notes, mêmes enveloppes exponentielles, même cloche FM. Sortie : `chimes.h` (PCM 16 bits
mono 22 050 Hz) dans le dossier du firmware, et facultativement des WAV pour écouter.

    python3 tools/desk_timer_chimes.py [--wav dossier]
"""

import argparse
import math
import struct
import wave
from pathlib import Path

RATE = 22050
TAU = 2 * math.pi
OUT_GAIN = 1.2  # même gain que l'export WAV de la maquette


class Ramp:
    """Automatisation d'un AudioParam : valeur posée, puis rampes exponentielles."""

    def __init__(self, default):
        self.events = []  # (temps, valeur, type)
        self.default = default

    def set(self, value, t):
        self.events.append((t, value, "set"))
        return self

    def exp(self, value, t):
        self.events.append((t, value, "exp"))
        return self

    def at(self, t):
        value, prev_t = self.default, 0.0
        for i, (et, ev, kind) in enumerate(self.events):
            if kind == "set":
                if t < et:
                    return value
                value, prev_t = ev, et
            else:
                if t < et:
                    span = et - prev_t
                    if span <= 0:
                        return ev
                    return value * (ev / value) ** ((t - prev_t) / span)
                value, prev_t = ev, et
        return value


def env(t0, peak, attack, dur):
    # Avant son départ, l'oscillateur Web Audio est muet : valeur nulle avant t0.
    return Ramp(0.0).set(0.0001, t0).exp(peak, t0 + attack).exp(0.0001, t0 + dur)


def wave_value(kind, phase):
    if kind == "triangle":
        x = (phase / TAU) % 1.0
        return 4 * x - 1 if x < 0.5 else 3 - 4 * x
    return math.sin(phase)


def add_tone(buf, t0, f, dur, peak, kind="sine", attack=0.006, detune=0.0, gain=None):
    """Oscillateur à fréquence fixe multiplié par son enveloppe."""
    g = env(t0, peak, attack, dur)
    f = f * 2 ** (detune / 1200)
    start, stop = math.ceil(t0 * RATE), min(len(buf), int((t0 + dur + 0.05) * RATE))
    for n in range(start, stop):
        t = n / RATE
        s = wave_value(kind, TAU * f * (t - t0)) * g.at(t)
        buf[n] += s * (gain(t) if gain else 1.0)


def add_fm_bell(buf, t0, f, dur, peak):
    mg = Ramp(1.0).set(f * 1.6, t0).exp(1.0, t0 + dur * 0.7)
    g = env(t0, peak, 0.004, dur)
    start, stop = math.ceil(t0 * RATE), min(len(buf), int((t0 + dur + 0.05) * RATE))
    phase = 0.0
    for n in range(start, stop):
        t = n / RATE
        inst = f + math.sin(TAU * f * 3.5 * (t - t0)) * mg.at(t)
        phase += TAU * inst / RATE
        buf[n] += math.sin(phase) * g.at(t)


def lowpass(signal, cutoff, q_db=1.0):
    """Biquad passe-bas RBJ, comme le BiquadFilterNode (Q exprimé en dB)."""
    q = 10 ** (q_db / 20)
    w0 = TAU * cutoff / RATE
    alpha = math.sin(w0) / (2 * q)
    cos = math.cos(w0)
    b0, b1, b2 = (1 - cos) / 2, 1 - cos, (1 - cos) / 2
    a0, a1, a2 = 1 + alpha, -2 * cos, 1 - alpha
    out, x1, x2, y1, y2 = [], 0.0, 0.0, 0.0, 0.0
    for x in signal:
        y = (b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0
        out.append(y)
        x2, x1, y2, y1 = x1, x, y1, y
    return out


def aube(n):
    pad = [0.0] * n
    t = 0.01
    for i, f in enumerate([293.66, 369.99, 440, 554.37]):
        g = Ramp(0.0).set(0.0001, t).exp(0.07, t + 0.5 + i * 0.08).exp(0.0001, t + 2.6)
        for k in range(math.ceil(t * RATE), min(n, int((t + 2.7) * RATE))):
            tt = k / RATE
            pad[k] += wave_value("triangle", TAU * f * (tt - t)) * g.at(tt)
    buf = lowpass(pad, 1400)
    add_fm_bell(buf, t + 0.45, 1318.5, 2.2, 0.08)
    return buf


def carillon(n):
    buf = [0.0] * n
    for i, f in enumerate([783.99, 987.77, 1174.66]):
        add_fm_bell(buf, 0.01 + i * 0.16, f, 2.4, 0.16)
    return buf


def kalimba(n):
    buf = [0.0] * n
    for f, d in [(880, 0), (1318.5, 0.2)]:
        add_tone(buf, 0.01 + d, f, 1.4, 0.22, attack=0.003)
        add_tone(buf, 0.01 + d, f * 4.07, 0.12, 0.05, attack=0.001)
    return buf


def goutte(n):
    buf = [0.0] * n
    for f0, f1, d, p in [(1500, 520, 0, 0.25), (1800, 700, 0.22, 0.14)]:
        t0 = 0.01 + d
        fr = Ramp(f0).set(f0, t0).exp(f1, t0 + 0.11)
        g = env(t0, p, 0.004, 0.35)
        phase = 0.0
        for k in range(math.ceil(t0 * RATE), min(n, int((t0 + 0.4) * RATE))):
            t = k / RATE
            phase += TAU * fr.at(t) / RATE
            buf[k] += math.sin(phase) * g.at(t)
    return buf


def arpege(n):
    buf = [0.0] * n
    for f, d, length in [(523.25, 0, 0.9), (659.25, 0.13, 0.9), (783.99, 0.26, 0.9), (1046.5, 0.39, 2.0)]:
        add_tone(buf, 0.01 + d, f, length, 0.2, attack=0.004)
        add_tone(buf, 0.01 + d, f * 3.93, 0.09, 0.05, attack=0.002)
    add_fm_bell(buf, 0.01 + 0.39, 2093, 1.6, 0.03)
    return buf


def vibra(n):
    buf = [0.0] * n
    t0 = 0.01
    trem = lambda t: 0.75 + 0.25 * math.sin(TAU * 5.2 * (t - t0)) if t >= t0 else 0.75
    for i, f in enumerate([349.23, 440, 523.25, 659.25]):
        add_tone(buf, t0 + i * 0.07, f, 2.8, 0.12, attack=0.005, gain=trem)
        add_tone(buf, t0 + i * 0.07, f * 4, 0.25, 0.02, attack=0.002, gain=trem)
    return buf


# Identifiant, nom affiché, durée, synthèse. L'ordre fixe les numéros utilisés par le firmware.
SOUNDS = [
    ("aube", "Aube", "Dawn", 3.0, aube),
    ("carillon", "Carillon", "Chimes", 3.0, carillon),
    ("kalimba", "Kalimba", "Kalimba", 1.8, kalimba),
    ("goutte", "Goutte", "Droplet", 1.0, goutte),
    ("arpege", "Arpège", "Arpeggio", 2.6, arpege),
    ("vibra", "Vibraphone", "Vibraphone", 3.2, vibra),
]


def render(fn, dur):
    n = int(math.ceil(dur * RATE))
    return [max(-1.0, min(1.0, s * OUT_GAIN)) for s in fn(n)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", default=str(Path(__file__).resolve().parent.parent / "firmware/desk_timer/chimes.h"))
    parser.add_argument("--wav", help="dossier où écrire aussi les WAV")
    args = parser.parse_args()

    lines = [
        "// Généré par tools/desk_timer_chimes.py : ne pas modifier à la main.",
        f"// PCM 16 bits signé, mono, {RATE} Hz.",
        "#pragma once",
        "#include <stdint.h>",
        "#include <stddef.h>",
        f"#define CHIME_RATE {RATE}",
        f"#define CHIME_COUNT {len(SOUNDS)}",
    ]
    table = []
    for ident, name, name_en, dur, fn in SOUNDS:
        pcm = [int(round(s * 32767)) for s in render(fn, dur)]
        peak = max(abs(s) for s in pcm) / 32767
        print(f"{ident:9s} {dur:.1f} s  crête {peak / OUT_GAIN:.2f}")
        body = ",".join(str(s) for s in pcm)
        lines.append(f"static const int16_t chime_{ident}[{len(pcm)}] = {{{body}}};")
        table.append(f'  {{"{ident}", "{name}", "{name_en}", chime_{ident}, {len(pcm)}}},')
        if args.wav:
            Path(args.wav).mkdir(parents=True, exist_ok=True)
            with wave.open(str(Path(args.wav) / f"chime_{ident}.wav"), "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(2)
                w.setframerate(RATE)
                w.writeframes(struct.pack(f"<{len(pcm)}h", *pcm))
    lines += [
        "struct ChimeData { const char *id; const char *name; const char *name_en; const int16_t *pcm; size_t samples; };",
        "static const ChimeData kChimes[CHIME_COUNT] = {",
        *table,
        "};",
    ]
    Path(args.out).write_text("\n".join(lines) + "\n")
    print(f"Écrit : {args.out}")


if __name__ == "__main__":
    main()
