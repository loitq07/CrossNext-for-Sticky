#!/usr/bin/env python3
"""Fail when a UI string cannot be drawn on the Jersey pixel cuts.

The renderer picks one face per drawn line (lib/GfxRenderer/FontFallback.h). A
character the pixel cut lacks either moves the whole line to the Ubuntu fallback
-- a different weight, and a different size beside its neighbours -- or, when the
fallback lacks something else on the line, is skipped. Either shows up on screen
as a line that does not match the rest of the screen, so catch it here.

    python tools_local/toybox/audit_font_coverage.py                 # vietnamese + english
    python tools_local/toybox/audit_font_coverage.py german french   # other translations

Exit status is 1 if any checked string would leave the pixel face. STR_WEB_*
strings are served to the browser, not drawn on the panel, and are skipped.
"""
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CUTS = [ROOT / f"src/apps_local/ui/fonts/toybox_{n}.h" for n in (10, 14, 20, 30)]
FALLBACK = ROOT / "lib/EpdFont/builtinFonts/ubuntu_12_regular.h"
INTERVAL = re.compile(r"\{\s*(0x[0-9A-Fa-f]+|\d+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\}")


def intervals(path):
    m = re.search(r"Intervals\[\] = \{(.*?)\};", path.read_text(encoding="utf-8"), re.S)
    return [(int(a, 0), int(b, 0)) for a, b, _ in INTERVAL.findall(m.group(1))]


def covers(table, cp):
    return any(a <= cp <= b for a, b in table)


def classify(text, pixel, fallback):
    """Mirror fontfallback::resolve for a pixel face with a single Ubuntu fallback."""
    cps = [ord(c) for c in text if ord(c) >= 0x80]
    miss_pixel = [c for c in cps if not covers(pixel, c)]
    if not miss_pixel:
        return "pixel", miss_pixel
    miss_fallback = [c for c in cps if not covers(fallback, c)]
    if len(miss_fallback) < len(miss_pixel):
        return ("fallback" if not miss_fallback else "fallback+gaps"), miss_pixel
    return "dropped", miss_pixel


def main(languages):
    fallback = intervals(FALLBACK)
    bad = 0
    for lang in languages:
        path = ROOT / "lib/I18n/translations" / f"{lang}.yaml"
        entries = [(k, v) for k, v in re.findall(r'^(STR_\w+):\s*"(.*)"\s*$', path.read_text(encoding="utf-8"), re.M)
                   if not k.startswith("STR_WEB_")]
        for cut in CUTS:
            pixel = intervals(cut)
            tally = Counter()
            offenders = []
            for key, value in entries:
                kind, missing = classify(value, pixel, fallback)
                tally[kind] += 1
                if kind != "pixel":
                    offenders.append((key, value, "".join(sorted({chr(c) for c in missing}))))
            print(f"{lang:12} {cut.stem:10} {dict(tally)}")
            if cut.stem == "toybox_14":
                for key, value, missing in offenders[:25]:
                    print(f"    {key}: {value[:60]!r} lacks {missing!r}")
            bad += len(offenders)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:] or ["vietnamese", "english"]))
