// The "how to play" card every game shows the first time you open it.
//
// One screen, one layout, one pair of buttons, so the rules for a new game read
// the same as the rules for the last one. GOT IT dismisses it for now; DON'T
// SHOW AGAIN writes a flag to NVS and it never appears on its own again.
//
// That flag is only safe because the top bar carries a "?" -- dismissing the
// card permanently hides it, it does not destroy it. Without a way back, "don't
// show again" would be a door that locks behind you, and nobody would dare
// press it.
#pragma once
#include <I18n.h>
#include <string.h>
#include "../chrome.h"
#include "decor.h"
#include "tool_icons.h"
#include "tools_ui.h"

namespace help {

constexpr int MAX_LINES = 12;

struct Text {
  const char* lines[MAX_LINES];
  bool game;    // which icon table the emblem comes from
  int8_t icon;  // index into it, -1 for a card with no emblem
};

// v2 (kit "SysHelp"): the dark button at the foot starts; above it a row with
// a switch, "Don't show this again", which the button then honours.
inline constexpr TRect OK_BTN{20, 714, 440, 60};
inline constexpr TRect NEVER_BTN{0, 628, 480, 76};  // the switch row
inline bool g_never = false;                        // the switch, until the card closes
inline const void* g_card = nullptr;                // whose switch it is
enum class Tap : uint8_t { None, Dismiss, Never, Toggle };  // Toggle: repaint

// NVS keys are short; "h_" plus the game's own name keeps them unique and
// readable in a dump.
inline void keyFor(const char* game, char* out, size_t n) {
  snprintf(out, n, "h_%s", game);
}

inline bool suppressed(Preferences& p, const char* game) {
  char k[16];
  keyFor(game, k, sizeof(k));
  return p.getBool(k, false);
}

inline void suppress(Preferences& p, const char* game) {
  char k[16];
  keyFor(game, k, sizeof(k));
  p.putBool(k, true);
}

// The heading is a parameter because not every card is about a game: the
// flashcards card explains a tool, and "HOW TO PLAY" over a study screen reads
// like a mistake. The caller's bar carries the app's name; the heading sits
// under it, bold, at the left (kit "SysHelp").
inline const char* helpLine(const Text& t, int i) {
  const char* src = t.lines[i];
  if (!src || !src[0]) return src;
  static constexpr StrId kBjIds[] = {StrId::STR_TB_HLP_BJ_1, StrId::STR_TB_HLP_BJ_2, StrId::STR_TB_HLP_BJ_3, StrId::STR_TB_HLP_BJ_4,
                                     StrId::STR_TB_HLP_BJ_5, StrId::STR_TB_HLP_BJ_6, StrId::STR_TB_HLP_BJ_7, StrId::STR_TB_HLP_BJ_8,
                                     StrId::STR_TB_HLP_BJ_9, StrId::STR_TB_HLP_BJ_10};
  static constexpr StrId kHlIds[] = {StrId::STR_TB_HLP_HL_1, StrId::STR_TB_HLP_HL_2, StrId::STR_TB_HLP_HL_3,
                                     StrId::STR_TB_HLP_HL_4, StrId::STR_TB_HLP_HL_5, StrId::STR_TB_HLP_HL_6,
                                     StrId::STR_TB_HLP_HL_7, StrId::STR_TB_HLP_HL_8, StrId::STR_TB_HLP_HL_9};
  static constexpr StrId kCdIds[] = {StrId::STR_TB_HLP_CD_1, StrId::STR_TB_HLP_CD_2, StrId::STR_TB_HLP_CD_3,
                                     StrId::STR_TB_HLP_CD_4, StrId::STR_TB_HLP_CD_5, StrId::STR_TB_HLP_CD_6,
                                     StrId::STR_TB_HLP_CD_7, StrId::STR_TB_HLP_CD_8, StrId::STR_TB_HLP_CD_9};
  static constexpr StrId kHnIds[] = {StrId::STR_TB_HLP_HN_1, StrId::STR_TB_HLP_HN_2, StrId::STR_TB_HLP_HN_3, StrId::STR_TB_HLP_HN_4,
                                     StrId::STR_TB_HLP_HN_5, StrId::STR_TB_HLP_HN_6, StrId::STR_TB_HLP_HN_7};
  static constexpr StrId kMmIds[] = {StrId::STR_TB_HLP_MM_1, StrId::STR_TB_HLP_MM_2, StrId::STR_TB_HLP_MM_3, StrId::STR_TB_HLP_MM_4,
                                     StrId::STR_TB_HLP_MM_5, StrId::STR_TB_HLP_MM_6, StrId::STR_TB_HLP_MM_7};
  static constexpr StrId kRcIds[] = {StrId::STR_TB_HLP_RC_1, StrId::STR_TB_HLP_RC_2, StrId::STR_TB_HLP_RC_3, StrId::STR_TB_HLP_RC_4,
                                     StrId::STR_TB_HLP_RC_5, StrId::STR_TB_HLP_RC_6, StrId::STR_TB_HLP_RC_7, StrId::STR_TB_HLP_RC_8};
  const StrId* table = nullptr;
  int count = 0;
  if (!t.game && t.icon == 15) {
    table = kBjIds;
    count = sizeof(kBjIds) / sizeof(kBjIds[0]);
  } else if (!t.game && t.icon == 16) {
    table = kHlIds;
    count = sizeof(kHlIds) / sizeof(kHlIds[0]);
  } else if (!t.game && t.icon == 17) {
    table = kCdIds;
    count = sizeof(kCdIds) / sizeof(kCdIds[0]);
  } else if (!t.game && t.icon == 18) {
    table = kHnIds;
    count = sizeof(kHnIds) / sizeof(kHnIds[0]);
  } else if (!t.game && t.icon == 19) {
    table = kMmIds;
    count = sizeof(kMmIds) / sizeof(kMmIds[0]);
  } else if (!t.game && t.icon == 11) {
    table = kRcIds;
    count = sizeof(kRcIds) / sizeof(kRcIds[0]);
  }
  if (table) {
    int nonEmptyIdx = 0;
    for (int k = 0; k < i; ++k) {
      if (t.lines[k] && t.lines[k][0]) ++nonEmptyIdx;
    }
    if (nonEmptyIdx < count) return I18N.get(table[nonEmptyIdx]);
  }
  return src;
}

inline void footer(ToolsCanvas& c, const TRect& ok, const TRect& sw, const char* label,
                   const char* way_back, bool light = false, bool = false) {
  const int W = c.width();
  const int sy = sw.y + (sw.h - 34) / 2;
  const int sx = sw.x + sw.w - 20 - 68;
  const int room = sx - 12 - (sw.x + 20);
  c.textClipped(sw.x + 20, sw.y + 12, room, tr(STR_TB_DONT_SHOW), TS_MED, true);
  char back[64];
  snprintf(back, sizeof(back), "%s", way_back);
  if (c.textWidth(back, TS_SMALL) > room) {
    char* cut = strstr(back, " brings this back");
    if (cut) *cut = 0;
  }
  c.textClipped(sw.x + 20, sw.y + 12 + c.textHeight(TS_MED) + 2, room, back, TS_SMALL, true);
  const int swR = light ? 6 : 0;
  if (g_never)
    c.fillRoundRect(sx, sy, 68, 34, swR, true);
  else
    c.drawRoundRect(sx, sy, 68, 34, swR, light ? 1 : 2, true);
  c.fillRoundRect(g_never ? sx + 68 - 32 : sx + 4, sy + 4, 28, 26, light ? 4 : 0, !g_never);
  if (light)
    c.ditherLine(sw.x + 20, sw.y + sw.h - 1, (sw.w < W ? sw.w : W) - 40);
  else
    c.fillRect(sw.x + 20, sw.y + sw.h - 1, (sw.w < W ? sw.w : W) - 40, 1, true);
  c.cdsButton(ok.x, ok.y, ok.w, ok.h, label, true, light, TS_LARGE);
}
inline const char* okLabel(const char* heading, bool = false) {
  if (strcmp(heading, "HOW TO PLAY") == 0) return tr(STR_TB_BTN_PLAY);
  return tr(STR_TB_BTN_GOT_IT);
}

inline void formatHeading(const char* heading, char* out, size_t n) {
  if (strcmp(heading, "HOW TO PLAY") == 0) {
    snprintf(out, n, "%s", tr(STR_TB_HEAD_PLAY));
    return;
  }
  if (strcmp(heading, "HOW TO USE") == 0) {
    snprintf(out, n, "%s", tr(STR_TB_HEAD_USE));
    return;
  }
  if (strcmp(heading, "RECIPES") == 0) {
    snprintf(out, n, "%s", tr(STR_TB_RCP_TITLE));
    return;
  }
  snprintf(out, n, "%s", heading);
}

inline void render(ToolsCanvas& c, const Text& t, const char* heading = "HOW TO PLAY",
                   const char* way_back = nullptr, int headerH = TOPBAR_H,
                   bool light = false, bool vi = false) {
  if (!way_back) way_back = tr(STR_TB_WAY_BACK_Q);
  if (g_card != &t) {
    g_never = false;
    g_card = &t;
  }
  char head[48];
  formatHeading(heading, head, sizeof(head));
  const int TOP = headerH + 16;
  constexpr int ICON = 76;
  c.text(20, TOP, head, TS_LARGE, true, true);
  int lines = 0;
  for (int i = 0; i < MAX_LINES && t.lines[i]; i++) lines++;
  const int top = TOP + c.textHeight(TS_LARGE) + 12, bottom = NEVER_BTN.y - 12;
  const int iconH = t.icon >= 0 ? ICON + 20 : 0;
  int LINE = lines > 0 ? (bottom - top - iconH) / lines : 32;
  if (LINE > 44) LINE = 44;
  if (LINE < 30) LINE = 30;
  int y = top + (bottom - top - iconH - lines * LINE) / 2;
  if (y < top) y = top;
  if (t.icon >= 0) {
    if (t.game)
      gicons::draw(c, t.icon, 20 + ICON / 2, y + ICON / 2, ICON);
    else
      ticons::draw(c, t.icon, 20 + ICON / 2, y + ICON / 2, ICON);
    y += ICON + 20;
  }
  TSize ts = TS_LARGE;
  for (int i = 0; i < lines; i++)
    if (c.textWidth(helpLine(t, i), TS_LARGE) > c.width() - 40) ts = TS_MED;
  for (int i = 0; i < lines; i++) {
    const char* ln = helpLine(t, i);
    if (ln[0]) c.text(20, y, ln, ts, true);
    y += LINE;
  }
  footer(c, OK_BTN, NEVER_BTN, okLabel(heading, vi), way_back, light, vi);
}

inline Tap hit(int x, int y) {
  if (NEVER_BTN.hit(x, y)) {
    g_never = !g_never;
    return Tap::Toggle;
  }
  if (OK_BTN.hit(x, y)) {
    const bool never = g_never;
    g_never = false;
    return never ? Tap::Never : Tap::Dismiss;
  }
  return Tap::None;
}

// The same card on a landscape screen (C4: Hanoi is played on its side): the
// emblem on the left, the rules beside it, the two buttons side by side along
// the foot. A card of up to nine lines fits under the heading.
inline constexpr TRect OK_WIDE{420, 384, 360, 60};
inline constexpr TRect NEVER_WIDE{0, 372, 410, 84};
inline void renderWide(ToolsCanvas& c, const Text& t, const char* heading, const char* way_back,
                       int headerH = TOPBAR_H, bool light = false, bool vi = false) {
  if (g_card != &t) {
    g_never = false;
    g_card = &t;
  }
  char head[48];
  formatHeading(heading, head, sizeof(head));
  const int TOP = headerH + 12;
  constexpr int ICON = 120;
  c.text(20, TOP, head, TS_LARGE, true, true);
  int lines = 0;
  for (int i = 0; i < MAX_LINES && t.lines[i]; i++) lines++;
  const int top = TOP + c.textHeight(TS_LARGE) + 8, bottom = NEVER_WIDE.y - 8;
  int LINE = lines > 0 ? (bottom - top) / lines : 32;
  if (LINE > 38) LINE = 38;
  if (LINE < 28) LINE = 28;
  const TSize ts = LINE >= 32 ? TS_LARGE : TS_MED;
  int y = top + (bottom - top - lines * LINE) / 2;
  if (y < top) y = top;
  if (t.icon >= 0) {
    const int iy = top + (bottom - top) / 2;
    if (t.game)
      gicons::draw(c, t.icon, 30 + ICON / 2, iy, ICON);
    else
      ticons::draw(c, t.icon, 30 + ICON / 2, iy, ICON);
  }
  for (int i = 0; i < lines; i++) {
    const char* ln = helpLine(t, i);
    if (ln[0]) c.text(t.icon >= 0 ? 190 : 20, y, ln, ts, true);
    y += LINE;
  }
  footer(c, OK_WIDE, NEVER_WIDE, okLabel(heading, vi), way_back, light, vi);
}
inline Tap hitWide(int x, int y) {
  if (NEVER_WIDE.hit(x, y)) {
    g_never = !g_never;
    return Tap::Toggle;
  }
  if (OK_WIDE.hit(x, y)) {
    const bool never = g_never;
    g_never = false;
    return never ? Tap::Never : Tap::Dismiss;
  }
  return Tap::None;
}

// --- the cards ---------------------------------------------------------------
// Kept to about 26 characters a line, which is what fits at this text size
// without the eye having to track back across the whole panel.

inline constexpr Text WORDLE{{
    "Guess the hidden 5-letter",
    "word in six tries. One word",
    "a day; New word for more.",
    "",
    "After each guess:",
    "black - right letter, right",
    "place",
    "striped - in the word, but",
    "somewhere else",
    "plain - not in the word",
},
                            true,
                            0};

inline constexpr Text MINES{{
    "Clear every square that",
    "has no mine under it.",
    "",
    "Tap to dig. A number says",
    "how many mines touch it.",
    "Hold to plant a flag.",
    "",
    "Your first tap is always",
    "safe. Tap a number whose",
    "flags are all placed to dig",
    "round it in one go.",
},
                            true,
                            1};

inline constexpr Text G2048{{
    "Swipe the board and every",
    "tile slides that way.",
    "",
    "Two equal tiles that meet",
    "merge into one, doubled.",
    "A new tile appears after",
    "every move.",
    "",
    "Reach 2048. Keep going",
    "until the board jams.",
},
                            true,
                            2};

inline constexpr Text XO{{
    "Three in a row wins.",
    "",
    "Play the Sticky, or hand",
    "it to a friend each turn.",
    "",
    "More > Rule: with 3 marks",
    "you only ever have three",
    "on the board. Place a",
    "fourth and your oldest",
    "lifts off - it is drawn",
    "faint for a turn first.",
},
                            true,
                            3};

inline constexpr Text SHIPS{{
    "Both fleets are hidden.",
    "Take turns firing.",
    "",
    "Place your five ships, or",
    "Shuffle them. Then tap a",
    "square to aim and tap it",
    "again to fire.",
    "",
    "Dot is a miss, black is a",
    "hit. A hit fires again",
    "(More can turn that off).",
},
                            false,
                            7};

inline constexpr Text FLASHCARDS{{
    "Cards come from your phone,",
    "or from the SD card.",
    "",
    "IMPORT: scan the QR, then",
    "paste them on your phone.",
    "CARD: a file in /decks, one",
    "card a line, front then back.",
    "",
    "SPACED REPEAT brings hard",
    "cards back sooner. JUST FLIP",
    "shuffles and keeps nothing.",
    "Side buttons grade cards too.",
},
                                 false,
                                 5};

// The readers' card earns its place differently from the games'. A game with
// no rules card is unplayable; a reader with no card is merely silent about
// everything it can do -- the page view has no chrome at all, so the corner
// that leaves, the middle that answers "where am I", and above all the power
// button that opens the options are all invisible until told.
inline constexpr Text BOOKS{{
    "A page fills the glass.",
    "",
    "Tap the left or right edge",
    "to turn. Manga volumes",
    "turn the other way round.",
    "",
    "Tap the middle to see the",
    "page number, the top-left",
    "corner to leave.",
    "",
    "The power button opens",
    "options and bookmarks.",
},
                            false,
                            9};

inline constexpr Text EPUB{{
    "Tap the left or right edge",
    "to turn the page, the",
    "top-left corner to leave.",
    "",
    "The power button opens",
    "options: contents, book-",
    "marks, and the text size.",
    "",
    "Your progress is kept on",
    "the card itself, so it",
    "follows the card between",
    "devices.",
},
                           false,
                           10};

inline constexpr Text SUDOKU{{
    "Fill every empty square so",
    "that each row, column and",
    "3x3 box holds 1 to 9 once.",
    "",
    "Tap a square, then a digit.",
    "Bold digits came with the",
    "puzzle; yours are slanted.",
    "",
    "Notes writes small pencil",
    "digits. Check strikes",
    "through any that are wrong.",
},
                            false,
                            8};

// --- C4 ------------------------------------------------------------------------

inline constexpr Text FOURROW{{
    "Drop discs into the seven",
    "columns. Four of yours in",
    "a row wins: across, up or",
    "on a slant.",
    "",
    "Tap a column to drop. The",
    "Sticky answers at once.",
    "",
    "Undo takes back your move",
    "and the Sticky's reply.",
},
                             false,
                             14};

inline constexpr Text BLACKJACK{{
    "Get nearer 21 than the",
    "dealer without going over.",
    "Picture cards count 10,",
    "aces 1 or 11.",
    "",
    "Hit takes a card, Stand",
    "keeps your total. Double",
    "doubles the bet for one",
    "more card.",
    "",
    "The dealer draws to 17.",
    "A blackjack pays 3 to 2.",
},
                               false,
                               15};

inline constexpr Text HILO{{
    "One card is showing. Will",
    "the next be higher or",
    "lower?",
    "",
    "Aces are high. The same",
    "rank is a push: the run",
    "goes on.",
    "",
    "One wrong guess ends the",
    "run. How long a streak",
    "can you make?",
},
                          false,
                          16};

inline constexpr Text CODE{{
    "The Sticky hides a row of",
    "symbols. Find it in ten",
    "tries.",
    "",
    "Fill a row, then Check.",
    "A solid peg: right symbol,",
    "right place. A ring: right",
    "symbol, wrong place.",
    "",
    "Easy never repeats a",
    "symbol; Hard hides five.",
},
                          false,
                          17};

// Shown on its side: nine lines at most, and wider ones.
inline constexpr Text HANOI{{
    "Move the whole tower to the",
    "goal peg on the right.",
    "",
    "Tap a peg to lift its top disc,",
    "then tap another to put it down.",
    "A disc never goes on a smaller one.",
    "",
    "Four discs take 15 moves at best;",
    "every disc more doubles it.",
},
                           false,
                           18};

inline constexpr Text MEMORY{{
    "Every symbol is on two",
    "cards. Turn two at a time.",
    "",
    "A pair stays face up. Two",
    "that differ go back down",
    "on your next tap.",
    "",
    "Find every pair in as few",
    "flips as you can.",
},
                            false,
                            19};

// --- C5 ------------------------------------------------------------------------

inline constexpr Text LEVEL{{
    "Lay the Sticky flat: the",
    "bubble shows both ways it",
    "leans.",
    "",
    "Stand it on an edge: one",
    "angle, and the screen",
    "turns to read upright.",
    "",
    "Set zero makes the surface",
    "it is on the level one.",
    "OK on the side does it too.",
},
                           false,
                           20};

inline constexpr Text WORLDCLOCK{{
    "Your time at the top, four",
    "cities under it: their time,",
    "the day, and how far ahead",
    "or behind they are.",
    "",
    "Tap a city to choose another.",
    "Not on the list? The list's",
    "More tab: + Custom city adds",
    "one from your phone.",
    "",
    "Summer time is followed.",
},
                                false,
                                22};

inline constexpr Text CLIMATE{{
    "The room: temperature,",
    "humidity, dew point, how",
    "warm it feels.",
    "",
    "The Sticky runs a little",
    "warm; More > Offset",
    "corrects it.",
    "",
    "For the weather outside:",
    "More > Weather location sets",
    "it from your phone, then",
    "tap Refresh.",
},
                             false,
                             21};

}  // namespace help
