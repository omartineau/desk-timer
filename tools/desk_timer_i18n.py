#!/usr/bin/env python3
"""Traductions du minuteur de bureau : contrôle de la table et caractères des polices.

    python3 tools/desk_timer_i18n.py            vérifie que chaque texte anglais passé à L() a sa
                                                ligne dans firmware/desk_timer/i18n.cpp
    python3 tools/desk_timer_i18n.py glyphs zh  caractères chinois (ou ja : japonais) affichés à
                                                l'écran, pour tools/desk_timer_fonts.sh
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SKETCH = ROOT / "firmware/desk_timer"
LANGS = ["es", "pt", "zh", "ja"]
LIT = r'"(?:[^"\\]|\\.)*"'


def unquote(lit):
    return lit[1:-1].replace('\\"', '"').replace("\\\\", "\\")


def table():
    src = (SKETCH / "i18n.cpp").read_text()
    rows = {}
    for m in re.finditer(r"\{\s*(" + LIT + r"(?:\s*,\s*" + LIT + r"){4})\s*\}", src):
        cells = [unquote(c) for c in re.findall(LIT, m.group(1))]
        if cells[0] in rows:
            sys.exit(f"i18n.cpp : « {cells[0]} » apparaît deux fois")
        rows[cells[0]] = dict(zip(LANGS, cells[1:]))
    return rows


def keys(path):
    """Textes anglais passés à L(français, anglais) dans un fichier."""
    src = path.read_text()
    return [unquote(m.group(1)) for m in re.finditer(r"\bL\(\s*" + LIT + r"\s*,\s*(" + LIT + r")\s*\)", src)]


def chime_names():
    src = (ROOT / "tools/desk_timer_chimes.py").read_text()
    return [unquote(m.group(1)) for m in re.finditer(r'\(\s*"\w+",\s*"[^"]*",\s*(' + LIT + r")", src)]


def main():
    rows = table()
    screen = keys(SKETCH / "ui.cpp")
    if len(sys.argv) == 3 and sys.argv[1] == "glyphs":
        lang = sys.argv[2]
        chars = {ch for k in screen if k in rows for ch in rows[k][lang] if ord(ch) > 0xFF}
        print("".join(sorted(chars)))
        return
    used = screen + keys(SKETCH / "net.cpp") + chime_names()
    errors = [f"sans traduction : « {k} »" for k in dict.fromkeys(used) if k not in rows]
    # L'espagnol et le portugais s'affichent avec Montserrat, limitée au Latin-1.
    for k in screen:
        for lang in ("es", "pt"):
            if k in rows and any(ord(ch) > 0xFF for ch in rows[k][lang]):
                errors.append(f"{lang} « {rows[k][lang]} » : caractère absent des polices de l'écran")
    for k in rows:
        if k not in used:
            print(f"ligne inutilisée : « {k} »", file=sys.stderr)
    if errors:
        sys.exit("\n".join(errors))
    print(f"{len(rows)} textes traduits en {', '.join(LANGS)}")


if __name__ == "__main__":
    main()
