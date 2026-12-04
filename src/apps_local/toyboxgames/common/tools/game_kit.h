// The games' shared look (C3, kit "Toybox v2 UI": 2048, XO, Wordle, Sudoku,
// Ships, Game result).
//
// Every game screen is built from the same few parts, so a person who has
// learnt one game has learnt where everything lives in all of them:
//
//   - the bar: Back top-left, the game's name, and More (three dots) top-right,
//     with a short corner note beside the dots ("3/6", "vs Sticky");
//   - stat boxes: a small label over a bold number, 2 px frame;
//   - choices: a thicker outline for the one that is on (owner: selection by
//     outline, not by a black fill -- the black slab is kept for THE action);
//   - stripes: the kit's 45-degree hatch, the 1-bit "half way" mark;
//   - the foot line: one short hint at 24 px under a dotted rule;
//   - More: a page of rows -- How to play, the level, settings, Clear record;
//   - the result screen: a tracked label, a black slab with the verdict, a
//     line of detail, up to three stat boxes, and two buttons at the foot.
//
// Nothing in here knows which game it is drawing for.
#pragma once
#include "chrome.h"
#include "help.h"

namespace gk {

// --- the bar -----------------------------------------------------------------
inline void bar(ToolsHost& h, ToolsCanvas& c, const char* title, const char* corner = nullptr) {
  (void)c;
  h.cdsTopBar(title, corner, true);
}
inline bool isMore(ToolsHost& h, int x, int y) { return h.isCdsMoreTap(x, y); }

// --- parts -------------------------------------------------------------------
inline constexpr int STAT_H = 64;
// A small label over a bold value, styled by active CrossNext theme.
inline void stat(ToolsCanvas& c, const TRect& r, const char* label, const char* value, bool light = false) {
  const int radius = light ? 8 : 0;
  const int border = light ? 1 : 2;
  c.fillRoundRect(r.x, r.y, r.w, r.h, radius, false);
  c.drawRoundRect(r.x, r.y, r.w, r.h, radius, border, true);
  c.text(r.x + 10, r.y + 6, label, TS_SMALL, true);
  c.textClipped(r.x + 10, r.y + 6 + c.textHeight(TS_SMALL) + 2, r.w - 16, value, TS_LARGE, true, true);
}
inline void statInt(ToolsCanvas& c, const TRect& r, const char* label, int v, bool light = false) {
  char b[16];
  snprintf(b, sizeof(b), "%d", v);
  stat(c, r, label, b, light);
}
inline void statCentred(ToolsCanvas& c, const TRect& r, const char* value, const char* label, bool light = false) {
  const int radius = light ? 8 : 0;
  const int border = light ? 1 : 2;
  c.fillRoundRect(r.x, r.y, r.w, r.h, radius, false);
  c.drawRoundRect(r.x, r.y, r.w, r.h, radius, border, true);
  const int vh = c.textHeight(TS_LARGE), lh = c.textHeight(TS_SMALL);
  const int top = r.y + (r.h - vh - 4 - lh) / 2;
  c.textCentered(r.x + r.w / 2, top, value, TS_LARGE, true, true);
  c.textCentered(r.x + r.w / 2, top + vh + 4, label, TS_SMALL, true);
}

// A choice control: rounded outline in light theme, sharp border in dark theme.
inline void choice(ToolsCanvas& c, const TRect& r, const char* label, bool on, TSize sz = TS_MED, bool light = false) {
  const int radius = light ? 6 : 0;
  const int border = on ? (light ? 2 : 3) : 1;
  c.fillRoundRect(r.x, r.y, r.w, r.h, radius, false);
  c.drawRoundRect(r.x, r.y, r.w, r.h, radius, border, true);
  c.textInBox(r.x, r.y, r.w, r.h, label, sz, true, on);
}

// The 45-degree hatch: 2 px of ink on a 5 px pitch.
inline void stripes(ToolsCanvas& c, int x, int y, int w, int h) {
  for (int yy = 0; yy < h; yy++) {
    int start = (3 - yy % 5 + 5) % 5;
    if (start >= 4) {
      c.fillRect(x, y + yy, 1, 1, true);
    }
    for (int xx = start; xx < w; xx += 5) c.fillRect(x + xx, y + yy, xx + 2 <= w ? 2 : 1, 1, true);
  }
}

inline constexpr int FOOT_Y = SCREEN_H - 44;
inline void foot(ToolsCanvas& c, const char* text, bool light = false) {
  if (!text || !text[0]) return;
  const int fy = c.height() - 44;
  if (light) {
    c.ditherLine(0, fy, c.width());
  } else {
    c.fillRect(0, fy, c.width(), 1, true);
  }
  c.textCentered(c.width() / 2, fy + (44 - c.textHeight(TS_MED)) / 2 + 1, text, TS_MED, true);
}

// The black slab a verdict sits on: white bold text, padded to its width.
inline void slab(ToolsCanvas& c, int cx, int y, const char* text, TSize sz = TS_HUGE, bool light = false) {
  const int w = c.textWidth(text, sz, true) + 32, h = c.textHeight(sz) + 16;
  c.fillRoundRect(cx - w / 2, y, w, h, light ? 8 : 0, true);
  c.textInBox(cx - w / 2, y, w, h, text, sz, false, true);
}

// --- More --------------------------------------------------------------------
struct Row {
  const char* label;
  const char* value;  // nullptr for an action
  bool armed;         // drawn inverted: one tap from doing it
};
inline constexpr int MENU_Y = 86, MENU_ROW = 66, MENU_X = 16;
inline constexpr int MENU_MAX = 8;
inline TRect menuRect(int i, int w = SCREEN_W) {
  return TRect{MENU_X, MENU_Y + i * MENU_ROW, w - 2 * MENU_X, MENU_ROW - 4};
}
inline void menu(ToolsHost& h, ToolsCanvas& c, const char* title, const Row* rows, int n) {
  h.cdsTopBar(title, nullptr, false);
  const bool light = h.cdsLightHeader();
  const bool vi = h.cdsIsVi();
  const int startY = h.cdsHeaderHeight() + 14;
  for (int i = 0; i < n && i < MENU_MAX; i++) {
    const TRect r{MENU_X, startY + i * MENU_ROW, c.width() - 2 * MENU_X, MENU_ROW - 4};
    if (rows[i].armed) {
      c.fillRoundRect(r.x, r.y, r.w, r.h, light ? 6 : 0, true);
      const char* q = vi ? "Xoá toàn bộ kỷ lục?" : "Clear the record?";
      const char* again = vi ? "Chạm lại" : "Tap again";
      const int qw = c.textWidth(q, TS_MED, true), aw = c.textWidth(again, TS_MED, true);
      const int ty = r.y + (r.h - c.textHeight(TS_MED)) / 2;
      if (qw + aw + 48 <= r.w) {
        c.text(r.x + 16, ty, q, TS_MED, false, true);
        c.text(r.x + r.w - 16 - aw, ty, again, TS_MED, false, true);
      } else {
        c.textInBox(r.x, r.y, r.w, r.h, again, TS_MED, false, true);
      }
      continue;
    }
    if (!light) {
      c.fillRect(r.x, r.y, r.w, r.h, false);
      c.drawRect(r.x, r.y, r.w, r.h, 1, true);
    } else {
      c.ditherLine(r.x, r.y + r.h + 1, r.w);
    }
    c.text(r.x + 16, r.y + (r.h - c.textHeight(TS_MED)) / 2, rows[i].label, TS_MED, true);
    if (rows[i].value) {
      const int vw = c.textWidth(rows[i].value, TS_MED, true);
      c.text(r.x + r.w - 16 - vw, r.y + (r.h - c.textHeight(TS_MED)) / 2, rows[i].value, TS_MED, true, true);
    } else {
      c.text(r.x + r.w - 16 - c.textWidth(">", TS_MED), r.y + (r.h - c.textHeight(TS_MED)) / 2, ">", TS_MED, true);
    }
  }
  foot(c, "", light);
}
inline int menuHit(int x, int y, int n, int w = SCREEN_W, int startY = MENU_Y) {
  for (int i = 0; i < n && i < MENU_MAX; i++) {
    const TRect r{MENU_X, startY + i * MENU_ROW, w - 2 * MENU_X, MENU_ROW - 4};
    if (r.hit(x, y)) return i;
  }
  return -1;
}

// --- How to play ---------------------------------------------------------------
inline void rules(ToolsCanvas& c, const help::Text& t, bool game = true) {
  if (game)
    help::render(c, t, "HOW TO PLAY", "More > How to play brings this back");
  else
    help::render(c, t, "HOW TO USE", "More > How to use brings this back");
}

// --- the result screen -----------------------------------------------------------
inline constexpr TRect RES_LEFT{20, FOOT_Y - 84, 214, 64};
inline constexpr TRect RES_RIGHT{246, FOOT_Y - 84, 214, 64};
inline constexpr int RES_STAT_Y = 384;
struct Stat {
  const char* value;
  const char* label;
};
inline void result(ToolsCanvas& c, const char* label, const char* verdict, const char* line,
                   const Stat* stats, int nStats, const char* left, const char* right, bool light = false) {
  const int w = c.width();
  c.textTrackedCentered(w / 2, 198, label, TS_SMALL, true, false, 3);
  slab(c, w / 2, 230, verdict, TS_LARGE, light);
  if (line && line[0]) c.textCentered(w / 2, 312, line, TS_MED, true);
  if (nStats > 0) {
    const int gap = 10, bw = (w - 40 - (nStats - 1) * gap) / nStats;
    for (int i = 0; i < nStats; i++)
      statCentred(c, TRect{20 + i * (bw + gap), RES_STAT_Y, bw, 82}, stats[i].value, stats[i].label, light);
  }
  if (left) c.cdsButton(RES_LEFT.x, RES_LEFT.y, RES_LEFT.w, RES_LEFT.h, left, false, light, TS_LARGE);
  if (right) c.cdsButton(RES_RIGHT.x, RES_RIGHT.y, RES_RIGHT.w, RES_RIGHT.h, right, true, light, TS_LARGE);
}

}  // namespace gk
