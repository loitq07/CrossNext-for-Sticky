#!/usr/bin/env python3
"""Extend the Jersey 25 pixel cuts with Vietnamese, Spanish, punctuation and arrows.

Preserves the reviewed ASCII cuts verbatim (first 95 glyphs, metrics and bitmap
bytes) and rebuilds every other glyph from them, so the script is idempotent and
cannot move a baseline, advance or line height.

Everything is derived from the cut's own ASCII glyphs rather than from a fixed
pixel unit, so a mark is as heavy as the letter it sits on:

  * stem        width of "I"; the stroke weight of the cut (3/4/6/8 px).
  * unit        half a stem; marks are drawn on a grid of this size.
  * dot below   the tittle of "i", copied -- the same dot the font already uses.
  * arrows      the cut's own ">" head plus a shaft as thick as "-".
  * punctuation reuses ".", "'", '"', "-", "+", "x" and "H" so weight, height and
                position follow the cut.

The earlier version used cap // 12 as the unit, which is 1 px for the 10 and 14
cuts: a 1 px dot below an "a" on a 4 px stem, invisible on e-ink. See
docs/vi-font-audit.md.
"""
from pathlib import Path
import re
import unicodedata

ROOT = Path(__file__).resolve().parents[2]

SPANISH_EXTRA = "¡¿ÜüÑñ"
SIZES = (10, 14, 20, 30)


def get_vietnamese_chars():
    v_raw = """
    aàảãáạ
    ăằẳẵắặ
    âầẩẫấậ
    eèẻẽéẹ
    êềểễếệ
    iìỉĩíị
    oòỏõóọ
    ôồổỗốộ
    ơờởỡớợ
    uùủũúụ
    ưừửữứự
    yỳỷỹýỵ
    dđ
    """
    chars = set()
    for line in v_raw.splitlines():
        for ch in line.strip():
            chars.add(ch)
            chars.add(ch.upper())
    for ch in SPANISH_EXTRA:
        chars.add(ch)
    return sorted(ch for ch in chars if ord(ch) >= 128)


# ---- small bitmap helpers -------------------------------------------------

def blank(w, h):
    return [[False] * w for _ in range(h)]


def trim(rows):
    """Crop to the ink bounding box; returns (rows, x0)."""
    cols = [x for x in range(len(rows[0])) if any(r[x] for r in rows)]
    lines = [y for y, r in enumerate(rows) if any(r)]
    if not cols:
        return [[False]], 0
    x0, x1, y0, y1 = cols[0], cols[-1], lines[0], lines[-1]
    return [r[x0:x1 + 1] for r in rows[y0:y1 + 1]], x0


def mirror_x(rows):
    return [list(reversed(r)) for r in rows]


def rotate180(rows):
    return [list(reversed(r)) for r in reversed(rows)]


def stamp(rows, x, y, w, h):
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            if 0 <= yy < len(rows) and 0 <= xx < len(rows[0]):
                rows[yy][xx] = True


def pen_line(rows, x0, y0, x1, y1, t):
    """Stamp a t x t pen along a line: a stroke whose weight follows the cut."""
    n = max(abs(x1 - x0), abs(y1 - y0), 1)
    for i in range(n + 1):
        stamp(rows, x0 + round((x1 - x0) * i / n), y0 + round((y1 - y0) * i / n), t, t)


def widen(rows, new_w):
    """Stretch a flat bar by repeating its centre column."""
    w = len(rows[0])
    if new_w <= w:
        return [r[:] for r in rows]
    mid = w // 2
    extra = new_w - w
    return [r[:mid] + [r[mid]] * extra + r[mid:] for r in rows]


def extend_font(path: Path):
    source = path.read_text(encoding="utf-8")
    name = path.stem

    bm = re.search(r"static const uint8_t " + name + r"Bitmaps\[\d+\] = \{(.*?)\};", source, re.S)
    gs = re.search(r"static const EpdGlyph " + name + r"Glyphs\[\] = \{(.*?)\};", source, re.S)
    if not bm or not gs:
        print(f"Skipping {path.name}: not a standard EpdFont header")
        return

    all_glyph_lines = re.findall(r"^\s*\{([-\d, \t]+)\},", gs[1], re.M)
    glyphs = [list(map(int, x.split(","))) for x in all_glyph_lines][:95]
    end = glyphs[-1][-1] + glyphs[-1][-2]
    data = bytearray(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]+)", bm[1]))[:end]

    def pixels(g):
        w, h, advance, left, top, count, offset = g
        return [[bool(data[offset + (y * w + x) // 8] & (128 >> ((y * w + x) % 8))) for x in range(w)] for y in range(h)]

    def append(rows, g):
        w = len(rows[0])
        h = len(rows)
        bits = [v for row in rows for v in row]
        packed = bytearray((len(bits) + 7) // 8)
        for n, v in enumerate(bits):
            if v:
                packed[n // 8] |= 128 >> (n % 8)
        result = [w, h, g[2], g[3], g[4], len(packed), len(data)]
        data.extend(packed)
        return result

    def A(ch):
        """ASCII glyph record (copy) and its pixels."""
        g = glyphs[ord(ch) - 32].copy()
        return g, pixels(g)

    # ---- measurements taken from the cut itself ---------------------------
    g_H, _ = A("H")
    g_I, _ = A("I")
    g_P, _ = A("+")
    g_hy, hy_rows = A("-")
    g_dot, dot_rows = A(".")
    g_x, x_rows = A("x")
    g_M, _ = A("M")
    cap = g_H[1]
    stem = g_I[0]
    unit = max(2, int(stem / 2 + 0.5))      # mark grid: half a stem
    mh = 3 * unit                           # mark box height
    gap = max(1, unit // 2)                 # air between letter and mark
    axis = g_P[4] - g_P[1] / 2              # height of the maths axis above baseline

    # tittle of "i": its rows up to the first blank row
    _, i_rows = A("i")
    tittle = []
    for r in i_rows:
        if not any(r):
            break
        tittle.append(r)
    tittle, _ = trim(tittle)

    # ---- tone marks -------------------------------------------------------
    # Cell templates scaled to the cut's own unit, so every mark is as heavy as a
    # half stem in both directions. Grave and acute are the cut's own backtick.
    def tmpl(cells):
        return [[c == "#" for c in row for _ in range(unit)] for row in cells for _ in range(unit)]

    g_bt, bt_rows = A("`")
    grave_mark, _ = trim(bt_rows)
    marks_by_name = {
        "grave": grave_mark,
        "acute": mirror_x(grave_mark),
        "hook": tmpl([".##", "..#", ".#."]),
        "tilde": tmpl([".##.#", "#.##."]),
        "tilde_c": tmpl([".##", "##."]),  # compact, beside a circumflex or breve
        "circ": tmpl([".#.", "#.#"]),
        "breve": tmpl(["#.#", ".#."]),
        "diaeresis": tmpl(["#.#"]),
    }

    def top_band(parts, sep=1):
        """Bottom-aligned row of marks; returns the band rows."""
        h = max(len(p) for p in parts)
        total = sum(len(p[0]) for p in parts) + sep * (len(parts) - 1)
        band = blank(total, h)
        x = 0
        for part in parts:
            for y, r in enumerate(part):
                for xx, v in enumerate(r):
                    if v:
                        band[h - len(part) + y][x + xx] = True
            x += len(part[0]) + sep
        return band

    def add_dot_below(rows):
        w = len(rows[0])
        dot = blank(w, len(tittle))
        x0 = max(0, (w - len(tittle[0])) // 2)
        for y, r in enumerate(tittle):
            for x, v in enumerate(r):
                if v and x0 + x < w:
                    dot[y][x0 + x] = True
        return rows + blank(w, gap) + dot

    def add_horn(rows):
        w = len(rows[0])
        h = len(rows)
        hw = unit
        new_rows = [row + [False] * hw for row in rows]
        for y in range(min(h, 3 * unit)):
            for dx in range(hw):
                new_rows[y][w + dx] = True
        return new_rows

    def make_D_stroke(rows, g):
        """The bar sticks out to the left of the stem, as in Eth: inside the
        bowl it would read as a B."""
        h = len(rows)
        ext = unit
        rows = [[False] * ext + r for r in rows]
        g[3] -= ext
        cy = h // 2 - unit // 2
        for dy in range(unit):
            for x in range(ext + stem):
                rows[cy + dy][x] = True
        return rows

    def make_d_stroke(rows):
        """A bar across the stem with one clear row between it and the bowl."""
        w = len(rows[0])
        sx = rows[0].index(True)  # where the stem starts
        bowl = next(y for y, r in enumerate(rows) if any(r[:sx]))
        t = max(1, unit - 1)
        for dy in range(t):
            y = bowl - 1 - t + dy
            if y >= 0:
                rows[y] = [True] * w
        return rows

    created = {}  # cp -> (rows, glyph)

    # ---- punctuation and symbols, all derived from ASCII ------------------
    def put(cp, rows, g):
        created[cp] = (rows, g)

    def centered_top(h):
        return round(axis + h / 2)

    # U+00B7 middle dot: the period, lifted to the axis
    g = g_dot.copy()
    g[4] = centered_top(len(dot_rows))
    put(0x00B7, [r[:] for r in dot_rows], g)

    # U+2026 ellipsis: three periods on the period's own advance
    cell = round(g_dot[2] / 16)
    ew = 2 * cell + len(dot_rows[0])
    rows = blank(ew, len(dot_rows))
    for k in range(3):
        for y, r in enumerate(dot_rows):
            for x, v in enumerate(r):
                if v:
                    rows[y][k * cell + x] = True
    g = g_dot.copy()
    g[2] = 3 * g_dot[2]
    put(0x2026, rows, g)

    # quotes: the straight ones, turned for the opening forms
    g_ap, ap_rows = A("'")
    g_q, q_rows = A('"')
    put(0x2019, [r[:] for r in ap_rows], g_ap.copy())
    put(0x2018, rotate180(ap_rows), g_ap.copy())
    put(0x201D, [r[:] for r in q_rows], g_q.copy())
    put(0x201C, rotate180(q_rows), g_q.copy())

    # dashes: the hyphen, stretched; the minus sits on the plus's bar
    def dash(new_w, top):
        rows = widen(hy_rows, new_w)
        g = g_hy.copy()
        g[2] = g_hy[2] + (new_w - len(hy_rows[0])) * 16
        g[4] = top
        return rows, g

    en_w = round(len(hy_rows[0]) * 1.35)
    em_w = max(g_M[0], en_w + 2)
    rows, g = dash(en_w, g_hy[4])
    put(0x2013, rows, g)
    rows, g = dash(em_w, g_hy[4])
    put(0x2014, rows, g)
    minus_rows = widen(hy_rows, g_P[0])
    g = g_P.copy()
    g[1] = len(minus_rows)
    g[4] = centered_top(len(minus_rows))
    put(0x2212, minus_rows, g)

    # U+00D7 multiplication sign: the "x", centred on the axis
    g = g_x.copy()
    g[2] = g_P[2]
    g[4] = centered_top(len(x_rows))
    put(0x00D7, [r[:] for r in x_rows], g)

    # U+2022 bullet: a chamfered square on the axis
    s = max(4, g_P[1] * 2 // 3)
    rows = blank(s, s)
    stamp(rows, 0, 0, s, s)
    c = 2 if s >= 14 else 1
    for (cx0, cy0) in ((0, 0), (s - c, 0), (0, s - c), (s - c, s - c)):
        for yy in range(cy0, cy0 + c):
            for xx in range(cx0, cx0 + c):
                rows[yy][xx] = False
    g = g_P.copy()
    g[0] = s
    g[1] = s
    g[3] = g_P[3] + (g_P[0] - s) // 2
    g[4] = centered_top(s)
    put(0x2022, rows, g)

    # U+00B0 degree: a chamfered ring at cap height
    outer = max(6, round(cap * 0.45))
    stroke = max(2, int(stem * 0.65 + 0.5))
    while outer - 2 * stroke < 2 and stroke > 1:
        stroke -= 1
    rows = blank(outer, outer)
    stamp(rows, 0, 0, outer, outer)
    stamp_hole = outer - 2 * stroke
    for yy in range(stroke, stroke + stamp_hole):
        for xx in range(stroke, stroke + stamp_hole):
            rows[yy][xx] = False
    c = 2 if outer >= 14 else 1
    for (cx0, cy0) in ((0, 0), (outer - c, 0), (0, outer - c), (outer - c, outer - c)):
        for yy in range(cy0, cy0 + c):
            for xx in range(cx0, cx0 + c):
                rows[yy][xx] = False
    g = [outer, outer, (outer + 2) * 16, g_H[3], g_H[4], 0, 0]
    put(0x00B0, rows, g)

    # U+00AB / U+00BB guillemets: two thick chevrons on the axis
    hc = max(7, round(g_x[1] * 0.85))
    hc += (hc + 1) % 2                      # odd, so the tip is one row
    tc = max(2, int(stem * 0.8 + 0.5))
    half = hc // 2
    one_w = half + tc
    step = max(tc + 1, half + 1)
    gw = one_w + step
    rows = blank(gw, hc + tc - 1)
    for k in range(2):
        ox = k * step
        pen_line(rows, ox + half, 0, ox, half, tc)
        pen_line(rows, ox, half, ox + half, 2 * half, tc)
    g = [gw, len(rows), (gw + 3) * 16, g_P[3], centered_top(len(rows)), 0, 0]
    put(0x00AB, rows, g)
    put(0x00BB, mirror_x(rows), g.copy())

    # arrows: the cut's own ">" head on a shaft as thick as "-"
    g_gt, gt_rows = A(">")
    head_w = len(gt_rows[0])
    head_h = len(gt_rows)
    shaft_len = round(head_w * 0.6)
    aw = shaft_len + head_w
    rows = blank(aw, head_h)
    tA = len(hy_rows)
    y0 = (head_h - tA) // 2
    for yy in range(y0, y0 + tA):
        for xx in range(aw - head_w // 2):
            rows[yy][xx] = True
    for y, r in enumerate(gt_rows):
        for x, v in enumerate(r):
            if v:
                rows[y][shaft_len + x] = True
    g = [aw, head_h, (aw + 3) * 16, 0, g_gt[4], 0, 0]
    put(0x2192, rows, g)
    put(0x2190, mirror_x(rows), g.copy())

    # ---- Vietnamese and Spanish letters -----------------------------------
    for ch in get_vietnamese_chars():
        cp = ord(ch)
        if ch == "¡":
            g, rows = A("!")
            rows = rotate180(rows)
            g[4] = g[1] - max(0, g[1] // 6)
            put(cp, rows, g)
            continue
        if ch == "¿":
            g, rows = A("?")
            rows = rotate180(rows)
            g[4] = g[1] - max(0, g[1] // 6)
            put(cp, rows, g)
            continue
        if ch == "Đ":
            g, rows = A("D")
            put(cp, make_D_stroke(rows, g), g)
            continue
        if ch == "đ":
            g, rows = A("d")
            put(cp, make_d_stroke(rows), g)
            continue

        nfd = unicodedata.normalize("NFD", ch)
        base_char = nfd[0]
        marks = {unicodedata.name(m) for m in nfd[1:]}
        if ord(base_char) < 32 or ord(base_char) > 126:
            continue
        g, rows = A(base_char)

        if "COMBINING HORN" in marks:
            rows = add_horn(rows)
            g[0] = len(rows[0])
            g[2] += unit * 16
        w = len(rows[0])
        body_w = g[0] if "COMBINING HORN" not in marks else g[0] - unit
        if "COMBINING DOT BELOW" in marks:
            rows = add_dot_below(rows)

        tone = next((t for t, n in (("acute", "COMBINING ACUTE ACCENT"), ("grave", "COMBINING GRAVE ACCENT"),
                                    ("hook", "COMBINING HOOK ABOVE"), ("tilde", "COMBINING TILDE")) if n in marks), None)
        shape = ("circ" if "COMBINING CIRCUMFLEX ACCENT" in marks else
                 "breve" if "COMBINING BREVE" in marks else
                 "diaeresis" if "COMBINING DIAERESIS" in marks else None)
        parts = []
        if shape:
            parts.append(marks_by_name[shape])
        if tone:
            # beside the circumflex or breve (left for the grave), as capitals are set
            mark = marks_by_name["tilde_c" if tone == "tilde" and shape else tone]
            if tone == "grave" and shape:
                parts.insert(0, mark)
            else:
                parts.append(mark)
        if parts:
            band = top_band(parts)
            if base_char == "i":  # the accent replaces the tittle
                dot_end = 0
                while dot_end < len(rows) and any(rows[dot_end]):
                    dot_end += 1
                for y in range(dot_end):
                    rows[y] = [False] * w
            bw = len(band[0])
            x0 = round((body_w - 1) / 2 - (bw - 1) / 2)
            if x0 < 0 or x0 + bw > w:  # overhang: widen the glyph, keep its advance
                lp = max(0, -x0)
                rp = max(0, x0 + bw - w)
                rows = [[False] * lp + r + [False] * rp for r in rows]
                g[3] -= lp
                w += lp + rp
                x0 += lp
            top = blank(w, len(band))
            for y, r in enumerate(band):
                for xx, v in enumerate(r):
                    if v:
                        top[y][x0 + xx] = True
            rows = top + blank(w, gap) + rows
            g[4] += len(band) + gap

        created[cp] = (rows, g)

    # ---- write ------------------------------------------------------------
    sorted_cps = sorted(created)
    extra = []
    for cp in sorted_cps:
        rows, g = created[cp]
        g = g.copy()
        g[0] = len(rows[0])
        g[1] = len(rows)
        extra.append((cp, append(rows, g)))

    intervals = [(0x20, 0x7E, 0)]
    cps = [cp for cp, _ in extra]
    start, last, idx = cps[0], cps[0], 95
    for i in range(1, len(cps)):
        if cps[i] == last + 1:
            last = cps[i]
        else:
            intervals.append((start, last, idx))
            idx = 95 + i
            start = last = cps[i]
    intervals.append((start, last, idx))

    bitmap_str = "static const uint8_t " + name + "Bitmaps[" + str(len(data)) + "] = {\n"
    bitmap_str += "".join("    " + ", ".join(f"0x{x:02X}" for x in data[i:i + 18]) + ",\n" for i in range(0, len(data), 18))
    bitmap_str += "};"
    source = source[:bm.start()] + bitmap_str + source[bm.end():]

    gs = re.search(r"static const EpdGlyph " + name + r"Glyphs\[\] = \{(.*?)\};", source, re.S)
    glyph_block = "static const EpdGlyph " + name + "Glyphs[] = {\n"
    for i, g in enumerate(glyphs):
        label = chr(32 + i) if i != 60 else "backslash"
        glyph_block += f"    {{{', '.join(map(str, g))}}},  // {label}\n"
    for cp, g in extra:
        glyph_block += f"    {{{', '.join(map(str, g))}}},  // U+{cp:04X}\n"
    glyph_block += "};"
    source = source[:gs.start()] + glyph_block + source[gs.end():]

    interval_block = "static const EpdUnicodeInterval " + name + "Intervals[] = {\n"
    for a, b, i in intervals:
        interval_block += f"    {{0x{a:X}, 0x{b:X}, {i}}},\n"
    interval_block += "};"
    source = re.sub(r"static const EpdUnicodeInterval " + name + r"Intervals\[\] = \{.*?\};", interval_block, source,
                    flags=re.S)
    source = re.sub(r"(" + name + r"Intervals,\s*)\d+,", lambda m: m.group(1) + str(len(intervals)) + ",", source)

    if "Vietnamese glyphs:" not in source:
        source = source.replace(" */", " * Vietnamese glyphs: tools_local/toybox/extend_vietnamese_fonts.py\n */", 1)

    path.write_text(source, encoding="utf-8", newline="\n")
    print(f"Updated {name}: stem {stem}, unit {unit}, +{len(extra)} glyphs, {len(intervals)} intervals, "
          f"bitmap {len(data)} bytes")


if __name__ == "__main__":
    for size in SIZES:
        target_path = ROOT / f"src/apps_local/ui/fonts/toybox_{size}.h"
        if target_path.exists():
            extend_font(target_path)
