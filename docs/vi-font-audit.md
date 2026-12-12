# Pixel font coverage audit (Vietnamese)

Found on a device: the What's New screen mixed pixel (Jersey 25) lines with thin
Ubuntu lines, and "Cài đặt" read as "Cai dat". Three causes, all in the pixel cuts
`toybox_10/14/20/30`:

1. **Marks too light.** `extend_vietnamese_fonts.py` sized marks as `cap // 12`,
   which is 1 px for the 10 and 14 cuts, against 3 and 4 px stems. A dot below was
   a single pixel. Marks are now drawn on a grid of half a stem, the dot below is
   the cut's own tittle, and a circumflex or breve with a tone puts the tone beside
   it (capitals would otherwise reach 10+ px above the ascender).
2. **Missing characters.** The cuts lacked `· … “ ” ‘ ’ – — ° × « » • −`. The
   renderer chooses one face per drawn line, so one such character moved the whole
   line to Ubuntu 12, at a different weight and size. They are now derived from
   the cut's own `.`, `'`, `"`, `-`, `+`, `x` and `H`. `→` and `←` use the cut's `>`
   head on a shaft as thick as `-`, instead of one 18x14 bitmap shared by all cuts.
3. **Fallback choice.** `fontfallback::resolve` only left the pixel face for a
   fallback that lost no character. A line with a character the cut lacks and an
   arrow the fallback lacks stayed on the pixel face and dropped the missing
   character silently. It now takes whichever face leaves fewer characters
   undrawn (a tie keeps the pixel face). Tile text (`toybox_10`) falls back to
   Ubuntu 10 rather than Ubuntu 12.

## Regenerating

```sh
python tools_local/toybox/extend_vietnamese_fonts.py     # rewrites toybox_{10,14,20,30}.h
python tools_local/toybox/audit_font_coverage.py         # must exit 0
```

The script keeps the first 95 (ASCII) glyphs byte for byte and rebuilds the rest,
so it is idempotent and cannot move a baseline or line height. The `ToyboxTokens.h`
cut metrics are unaffected.

`audit_font_coverage.py` mirrors the renderer's choice for every non-web string in
the given translations (default: Vietnamese and English) and exits 1 if any string
would leave the pixel face. Other languages still fall back for letters the cuts
do not have (ç, ö, ß, ł ...); pass their names to see how many.

Host test: `host-tests/font-fallback/run.sh` checks coverage, the dot-below weight
and the new selection rule.

## Not covered

- Strings built in C++ rather than the yaml tables: 46 files, mostly app-specific
  glyphs (`²`, `√`, `±`, `€`, CJK) that use their own faces.
- `⅓` in the recipe sample is now written `1/3`.
- Classic, Sans and Serif interface styles draw `→`/`←` through Ubuntu/Noto, which
  have no arrows.
