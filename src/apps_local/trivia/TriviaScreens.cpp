#include "TriviaScreens.h"

#include <I18n.h>
#include <cstdio>

#include "../ui/ToyboxFormat.h"

namespace triviaui {
namespace {

constexpr int16_t kMargin = 16;
constexpr int16_t kFooterHeight = 96;

fui::TextStyle textStyle(const fui::FontId font, const fui::TextAlign align,
                         const fui::Color colour = fui::Color::Black) {
  fui::TextStyle style;
  style.font = font;  // named even when it is the slot the component defaults to
  style.align = align;
  style.color = colour;
  return style;
}

// All-caps chrome: safe to ink-centre, because every glyph sits on the baseline.
void drawLabel(toybox::Screen& screen, const fui::Rect& box, const char* text, const fui::FontId font,
               const fui::TextAlign align, const toybox::CutMetrics& cut, const fui::Color colour = fui::Color::Black) {
  screen.target().text(toybox::inkCentred(screen.target(), box, textStyle(font, align, colour)), text,
                       textStyle(font, align, colour));
}

// Mixed-case prose: placed by its box and NEVER ink-centred. inkCentred solves
// for the cap band, so a clue set with it hangs every descender below the box.
//
// TextStyle::maxLines defaults to ONE. A clue handed to text() without raising
// it draws a single line and truncates the rest with U+2026, which Jersey has
// no glyph for -- so the sentence simply stops, the screenshot looks plausible,
// and the half with the answer in it is gone. The line count is derived from
// the box rather than picked, so a taller box wraps further with no second
// number to keep in step. The SDK caps at 16 lines.
void drawProse(toybox::Screen& screen, const fui::Rect& box, const char* text,
               const fui::TextAlign align = fui::TextAlign::Left) {
  fui::TextStyle style = textStyle(toybox::kBodyFont, align);
  const int16_t lineHeight = screen.target().lineHeight(style.font);
  const int lines = lineHeight > 0 ? box.height / lineHeight : 1;
  style.maxLines = static_cast<uint8_t>(lines < 1 ? 1 : (lines > 16 ? 16 : lines));
  screen.target().text(box, text, style);
}

// A hairline across the body. toybox::rule() takes a GfxRenderer, which a
// freestanding builder deliberately does not have, so screens draw their own.
void hairline(toybox::Screen& screen, const int16_t y) {
  const fui::Rect body = screen.body();
  screen.target().fill(fui::makeRect(static_cast<int16_t>(body.x + kMargin), y,
                                     static_cast<int16_t>(body.width - kMargin * 2), toybox::kHairline),
                       fui::Paint::solid(fui::Color::Black));
}

void chrome(toybox::Screen& screen, const char* title, const char* rightLabel) {
  fui::HeaderProps header;
  header.title = title;
  header.borderEdges = fui::EdgesNone;
  if (rightLabel && *rightLabel) {
    fui::TextStyle labelStyle;
    labelStyle.font = toybox::kSmallFont;
    header.rightReserve = screen.target().measureText(labelStyle.font, rightLabel, labelStyle).width + 12;
  }
  toybox::absoluteChrome(screen);
  toybox::headerBand(screen, header);

  // Drawn here rather than handed to header.rightLabel: the component centres
  // each run on its own line box, and the title's cut and the label's differ,
  // so sharing the band leaves their ink visibly apart. Every app in this fork
  // that passes a right label has this.
  if (rightLabel != nullptr && *rightLabel != '\0') {
    // The band's VISIBLE rows, matching headerBand()'s own centring. Boxed over
    // the whole band instead, the label centres partly in rows the bezel covers
    // and rides above the title it is meant to sit beside. Asked for rather
    // than rebuilt from the content top, which was a copy of the chrome's
    // geometry kept in an app file.
    const fui::Rect box = toybox::headerInkRect(screen).inset(fui::Insets{0, kMargin, 0, 0});
    drawLabel(screen, box, rightLabel, toybox::kSmallFont, fui::TextAlign::Right, toybox::kButtonCut,
              cds::headerForeground());
  }
}

// Difficulty as five pips, filled to the level. A number would need a legend;
// five marks need nothing, and they are the same idiom the shelf pages use.
void drawDifficulty(toybox::Screen& screen, const int16_t x, const int16_t y, const int level) {
  // No question, no meter. Drawing five empty pips beside a "no question at
  // this difficulty" message described a question that was not there, and the
  // filled count came from a default rather than from anything the player set.
  if (level <= 0) return;
  constexpr int16_t kPip = 9;
  constexpr int16_t kGap = 7;
  for (int i = 0; i < trivia::kDifficulties; ++i) {
    const fui::Rect pip{static_cast<int16_t>(x + i * (kPip + kGap)), y, kPip, kPip};
    if (i < level) {
      screen.target().fill(pip, fui::Paint::solid(fui::Color::Black));
    } else {
      screen.target().stroke(pip, fui::Paint::solid(fui::Color::Black), static_cast<uint8_t>(1));
    }
  }

  // Say what the pips ARE. Unlabelled, five of them filled to N reads as
  // "question N of 5" -- a cold tester was certain of that reading and chased a
  // phantom auto-advance bug for two rounds before doubting it. Filled-of-five
  // is the universal shape for progress, so the meter has to name itself.
  const fui::Rect box{static_cast<int16_t>(x + trivia::kDifficulties * (kPip + kGap) + 6), static_cast<int16_t>(y - 5),
                      220, static_cast<int16_t>(kPip + 10)};
  drawLabel(screen, box, tr(STR_TRIVIA_DIFFICULTY), toybox::kSmallFont, fui::TextAlign::Left, toybox::kButtonCut);
}

int16_t footerTop(const toybox::Screen& screen) {
  return static_cast<int16_t>(screen.body().y + screen.body().height - kFooterHeight);
}

// One wide action across the bottom, where a thumb rests.
void drawAction(toybox::Screen& screen, const char* label, const fui::ActionId action) {
  const fui::Rect body = screen.body();
  const fui::Rect box{static_cast<int16_t>(body.x + kMargin), static_cast<int16_t>(footerTop(screen) + 16),
                      static_cast<int16_t>(body.width - kMargin * 2), 64};
  screen.target().fill(box, fui::Paint::solid(fui::Color::Black));
  drawLabel(screen, box, label, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut, fui::Color::White);
  screen.frame().hit(box, action);
}

constexpr int16_t kAsideWidth = 132;
constexpr int16_t kAsideGap = 12;

// The narrow outlined box at the right of the footer. Outlined rather than
// filled because it is the rarer choice, and the black you can afford is
// inversely proportional to how often you want it pressed.
//
// Split out so it can be drawn WITHOUT a primary beside it, and so both callers
// derive the same x. A way out that moves under the finger when the question is
// answered would be its own bug.
void drawAsideAction(toybox::Screen& screen, const char* label, const fui::ActionId action) {
  const fui::Rect body = screen.body();
  const int16_t full = static_cast<int16_t>(body.width - kMargin * 2);
  const fui::Rect aside{static_cast<int16_t>(body.x + kMargin + full - kAsideWidth),
                        static_cast<int16_t>(footerTop(screen) + 16), kAsideWidth, 64};
  screen.target().stroke(aside, fui::Paint::solid(fui::Color::Black), 2);
  drawLabel(screen, aside, label, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut);
  screen.frame().hit(aside, action);
}

// Up to two outlined controls on their OWN ROW, immediately above the footer.
//
// This exists so a screen can gain a control without moving the one that is
// already there. The alternative -- widening drawAction into drawActionPair --
// shrinks the primary from full width to `full - kAsideWidth - kAsideGap` and
// moves its centre, so a player who has learned where the big bar is would hit
// the new control instead. This fork has a memory about exactly that
// (same-pixel-different-action), and the HIDDEN notice is the worst place to
// spend it: its primary is what continues the round.
//
// Sized and placed off footerTop, so it tracks the footer rather than being
// pinned to a number that a font change would strand.
void drawSecondRow(toybox::Screen& screen, const char* left, const fui::ActionId leftAction, const char* right,
                   const fui::ActionId rightAction) {
  if (left == nullptr && right == nullptr) return;
  const fui::Rect body = screen.body();
  const int16_t full = static_cast<int16_t>(body.width - kMargin * 2);
  const int16_t top = static_cast<int16_t>(footerTop(screen) - 60);
  const int16_t width = right != nullptr ? static_cast<int16_t>((full - kAsideGap) / 2) : full;

  if (left != nullptr) {
    const fui::Rect box{static_cast<int16_t>(body.x + kMargin), top, width, 52};
    screen.target().stroke(box, fui::Paint::solid(fui::Color::Black), 2);
    drawLabel(screen, box, left, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut);
    screen.frame().hit(box, leftAction);
  }
  if (right != nullptr) {
    const fui::Rect box{static_cast<int16_t>(body.x + kMargin + full - width), top, width, 52};
    screen.target().stroke(box, fui::Paint::solid(fui::Color::Black), 2);
    drawLabel(screen, box, right, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut);
    screen.frame().hit(box, rightAction);
  }
}

// Primary, plus TWO narrower outlined ones. Quizmaster needs three: advance,
// reject the question, and leave. Widths derive from the same constants as the
// pair so the right-hand control lines up across every screen in the app.
void drawActionTrio(toybox::Screen& screen, const char* primary, const fui::ActionId primaryAction, const char* second,
                    const fui::ActionId secondAction, const char* third, const fui::ActionId thirdAction) {
  const fui::Rect body = screen.body();
  const int16_t top = static_cast<int16_t>(footerTop(screen) + 16);
  const int16_t full = static_cast<int16_t>(body.width - kMargin * 2);
  const int16_t wide = static_cast<int16_t>(full - 2 * kAsideWidth - 2 * kAsideGap);

  const fui::Rect main{static_cast<int16_t>(body.x + kMargin), top, wide, 64};
  screen.target().fill(main, fui::Paint::solid(fui::Color::Black));
  drawLabel(screen, main, primary, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut, fui::Color::White);
  screen.frame().hit(main, primaryAction);

  const fui::Rect middle{static_cast<int16_t>(main.x + wide + kAsideGap), top, kAsideWidth, 64};
  screen.target().stroke(middle, fui::Paint::solid(fui::Color::Black), 2);
  drawLabel(screen, middle, second, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut);
  screen.frame().hit(middle, secondAction);

  drawAsideAction(screen, third, thirdAction);
}

// The primary action, plus the narrower outlined one beside it.
void drawActionPair(toybox::Screen& screen, const char* primary, const fui::ActionId primaryAction,
                    const char* secondary, const fui::ActionId secondaryAction) {
  const fui::Rect body = screen.body();
  const int16_t full = static_cast<int16_t>(body.width - kMargin * 2);
  const int16_t wide = static_cast<int16_t>(full - kAsideWidth - kAsideGap);

  const fui::Rect main{static_cast<int16_t>(body.x + kMargin), static_cast<int16_t>(footerTop(screen) + 16), wide, 64};
  screen.target().fill(main, fui::Paint::solid(fui::Color::Black));
  drawLabel(screen, main, primary, toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut, fui::Color::White);
  screen.frame().hit(main, primaryAction);

  drawAsideAction(screen, secondary, secondaryAction);
}

// ---------------------------------------------------------------------------
// The question. Chrome at the top, the clue as the card's face, one action
// under it -- so it reads as the same device as the rest of the shelf.
//
// Chosen from three arrangements rendered side by side (the others set the clue
// as a left-ragged column, and as the whole panel with no header at all). This
// one won on looking like the fork; see docs/apps/trivia.md.
void questionCard(toybox::Screen& screen, const QuestionModel& model) {
  chrome(screen, "TRIVIA", model.answer != nullptr ? tr(STR_TRIVIA_ANSWER) : tr(STR_TRIVIA_QUESTION));
  const fui::Rect body = screen.body();

  drawDifficulty(screen, static_cast<int16_t>(body.x + kMargin), static_cast<int16_t>(body.y + 20), model.difficulty);

  const int16_t top = static_cast<int16_t>(body.y + 56);
  const int16_t height = static_cast<int16_t>(footerTop(screen) - top - 24);
  drawProse(
      screen,
      fui::Rect{static_cast<int16_t>(body.x + kMargin), top, static_cast<int16_t>(body.width - kMargin * 2), height},
      model.clue, fui::TextAlign::Center);

  if (model.answer != nullptr) {
    hairline(screen, static_cast<int16_t>(footerTop(screen) - 96));
    drawLabel(screen, fui::Rect{body.x, static_cast<int16_t>(footerTop(screen) - 84), body.width, 64}, model.answer,
              toybox::kDisplayFont, fui::TextAlign::Center, toybox::kLargeCut);
    drawActionTrio(screen, tr(STR_UI_NEXT_1992D5), ActionNext, tr(STR_TRIVIA_HIDE), ActionFlag, tr(STR_TRIVIA_END),
                   ActionQuit);
  } else {
    drawActionPair(screen, tr(STR_TRIVIA_REVEAL), ActionReveal, tr(STR_TRIVIA_END), ActionQuit);
  }
}

}  // namespace

void buildQuestion(toybox::Screen& screen, const QuestionModel& model) { questionCard(screen, model); }

void buildNotice(toybox::Screen& screen, const NoticeModel& model) {
  chrome(screen, "TRIVIA", nullptr);
  const fui::Rect body = screen.body();

  const int16_t top = static_cast<int16_t>(body.y + 96);
  drawLabel(screen,
            fui::Rect{static_cast<int16_t>(body.x + kMargin), top, static_cast<int16_t>(body.width - kMargin * 2), 64},
            model.headline, toybox::kDisplayFont, fui::TextAlign::Center, toybox::kLargeCut);
  drawProse(screen,
            fui::Rect{static_cast<int16_t>(body.x + kMargin), static_cast<int16_t>(top + 88),
                      static_cast<int16_t>(body.width - kMargin * 2), 260},
            model.body, fui::TextAlign::Center);
  drawSecondRow(screen, model.secondLabel, model.secondAction, model.thirdLabel, model.thirdAction);
  if (model.actionLabel != nullptr) drawAction(screen, model.actionLabel, model.action);
}

// The front door. Three arrangements were rendered side by side before this one
// was chosen: the shipped list plus a hole, an "on this card" panel filling that
// hole with the pack's size, and a stated door with a paragraph of introduction.
//
// This won because the two modes ARE the decision, so they should be the screen.
// The panel version duplicated itself -- the difficulty row and the panel both
// said "Any difficulty" -- and the stated door spent a paragraph saying what the
// two buttons already say, which you would read every time you opened the app.
// See docs/apps/trivia.md.
// "SEEN" rather than "ANSWERED", deliberately: the flag is set when a question
// is SERVED, and Quizmaster serves questions that a room answers out loud and
// the device never scores. Calling that "answered" would be a number the app
// cannot actually stand behind.
//
// A count rather than a bar. At a few hundred of fifty thousand a bar is an
// empty rectangle, which reads as broken rather than as early.
void questionCount(char* out, const size_t n, const uint32_t count, const uint32_t seen) {
  if (count == 0) {
    out[0] = '\0';
    return;
  }
  if (seen == 0) {
    std::snprintf(out, n, count == 1 ? tr(STR_TRIVIA_Q_ON_CARD_ONE_FMT) : tr(STR_TRIVIA_Q_ON_CARD_MANY_FMT),
                  static_cast<unsigned>(count));
    return;
  }
  std::snprintf(out, n, tr(STR_TRIVIA_SEEN_OF_FMT), static_cast<unsigned>(seen), static_cast<unsigned>(count));
}

void difficultyLine(char* out, const size_t n, const int difficulty) {
  if (difficulty == 0) {
    std::snprintf(out, n, "%s", tr(STR_TRIVIA_ANY_DIFF));
  } else {
    std::snprintf(out, n, tr(STR_TRIVIA_LEVEL_OF_FMT), difficulty, trivia::kDifficulties);
  }
}

// One mode as a large tappable panel. The whole box is the hit region, so the
// target is the thing you can see rather than the words inside it.
void modeCard(toybox::Screen& screen, const fui::Rect& box, const char* title, const char* under,
              const fui::ActionId action, const int16_t value, const bool filled) {
  if (filled) {
    screen.target().fill(box, fui::Paint::solid(fui::Color::Black));
  } else {
    screen.target().stroke(box, fui::Paint::solid(fui::Color::Black), 2);
  }
  const fui::Color ink = filled ? fui::Color::White : fui::Color::Black;
  // Title and line CENTRED AS A GROUP, not pinned to the box's edges. Pinned, a
  // tall card puts the name at the top and the line at the bottom with a hole
  // between them, and reads as an empty panel with two captions.
  const int16_t mid = static_cast<int16_t>(box.y + box.height / 2);
  drawLabel(screen, fui::Rect{box.x, static_cast<int16_t>(mid - 44), box.width, 46}, title, toybox::kDisplayFont,
            fui::TextAlign::Center, toybox::kLargeCut, ink);
  drawLabel(screen, fui::Rect{box.x, static_cast<int16_t>(mid + 8), box.width, 34}, under, toybox::kSmallFont,
            fui::TextAlign::Center, toybox::kButtonCut, ink);
  screen.frame().hit(box, action, value);
}

void buildMenu(toybox::Screen& screen, const MenuModel& model) {
  chrome(screen, "TRIVIA", nullptr);
  const fui::Rect body = screen.body();
  char diff[48];
  difficultyLine(diff, sizeof(diff), model.difficulty);

  const int16_t left = static_cast<int16_t>(body.x + kMargin);
  const int16_t wide = static_cast<int16_t>(body.width - kMargin * 2);

  const int16_t top = static_cast<int16_t>(body.y + 24);
  const int16_t rowH = 62;
  const int16_t rowGap = 12;
  const int16_t rowsH = static_cast<int16_t>(rowH * 2 + rowGap);
  const int16_t rowsY = static_cast<int16_t>(footerTop(screen) - rowsH - 18);
  const int16_t cardH = static_cast<int16_t>((rowsY - top - 16 - 20) / 2);

  modeCard(screen, fui::Rect{left, top, wide, cardH}, tr(STR_TRIVIA_QUIZMASTER), tr(STR_TRIVIA_QUIZMASTER_SUB),
           ActionMenuRow, 0, true);
  modeCard(screen, fui::Rect{left, static_cast<int16_t>(top + cardH + 16), wide, cardH}, tr(STR_TRIVIA_SOLO),
           tr(STR_TRIVIA_SOLO_SUB), ActionMenuRow, 1, false);

  const fui::Rect diffBox{left, rowsY, wide, rowH};
  screen.target().stroke(diffBox, fui::Paint::solid(fui::Color::Black), 1);
  drawLabel(screen, fui::Rect{static_cast<int16_t>(left + 16), diffBox.y, 200, rowH}, tr(STR_TRIVIA_DIFFICULTY),
            toybox::kSmallFont, fui::TextAlign::Left, toybox::kButtonCut);
  drawLabel(screen, fui::Rect{left, diffBox.y, static_cast<int16_t>(wide - 16), rowH}, diff, toybox::kSmallFont,
            fui::TextAlign::Right, toybox::kButtonCut);
  screen.frame().hit(diffBox, ActionMenuRow, static_cast<int16_t>(MenuRow::Difficulty));

  const fui::Rect settingsBox{left, static_cast<int16_t>(rowsY + rowH + rowGap), wide, rowH};
  screen.target().stroke(settingsBox, fui::Paint::solid(fui::Color::Black), 1);
  drawLabel(screen, fui::Rect{static_cast<int16_t>(left + 16), settingsBox.y, 240, rowH}, tr(STR_TRIVIA_SETTINGS),
            toybox::kSmallFont, fui::TextAlign::Left, toybox::kButtonCut);
  screen.frame().hit(settingsBox, ActionMenuRow, static_cast<int16_t>(MenuRow::Settings));

  if (model.packCount > 0) {
    char count[64];
    questionCount(count, sizeof(count), model.packCount, model.seenCount);
    drawLabel(screen, fui::Rect{body.x, static_cast<int16_t>(footerTop(screen) + 20), body.width, 40}, count,
              toybox::kSmallFont, fui::TextAlign::Center, toybox::kButtonCut);
  }
}

void buildSettings(toybox::Screen& screen, const SettingsModel& model) {
  chrome(screen, tr(STR_TRIVIA_SETTINGS), nullptr);
  screen.insetContent(fui::Insets{toybox::kGutter * 3, toybox::kMargin, toybox::kMargin, toybox::kMargin});

  fui::ButtonProps back;
  back.label = tr(STR_INSIDER_BACK_MENU);
  back.action = ActionCloseSettings;
  back.borderEdges = fui::EdgesNone;
  screen.button(back, screen.takeBottom(toybox::kPillHeight));

  char hiddenValue[24] = {};
  char hiddenSub[96] = {};

  fui::ListItem rows[static_cast<int>(SettingRow::Count)] = {};
  rows[static_cast<int>(SettingRow::UsCentric)].label = tr(STR_TRIVIA_US_QUESTIONS);
  rows[static_cast<int>(SettingRow::UsCentric)].value = model.usCentric ? tr(STR_TRIVIA_ON) : tr(STR_TRIVIA_OFF);
  rows[static_cast<int>(SettingRow::UsCentric)].subtitle = tr(STR_TRIVIA_US_SUB);

  rows[static_cast<int>(SettingRow::Sync)].label = tr(STR_INSTA_SYNC);
  rows[static_cast<int>(SettingRow::Sync)].value = "";
  rows[static_cast<int>(SettingRow::Sync)].subtitle = model.packLine;

  rows[static_cast<int>(SettingRow::Hidden)].label = tr(STR_TRIVIA_HIDDEN_QUESTIONS);
  std::snprintf(hiddenValue, sizeof(hiddenValue), "%u", static_cast<unsigned>(model.hidden));
  rows[static_cast<int>(SettingRow::Hidden)].value = hiddenValue;
  if (model.hidden == 0) {
    std::snprintf(hiddenSub, sizeof(hiddenSub), "%s", tr(STR_TRIVIA_NONE_HIDDEN));
  } else if (model.pending > 0) {
    std::snprintf(hiddenSub, sizeof(hiddenSub), tr(STR_TRIVIA_SHOW_AGAIN_PENDING_FMT),
                  static_cast<unsigned>(model.pending));
  } else {
    std::snprintf(hiddenSub, sizeof(hiddenSub), "%s", tr(STR_TRIVIA_SHOW_AGAIN));
  }
  rows[static_cast<int>(SettingRow::Hidden)].subtitle = hiddenSub;

  for (int i = 0; i < static_cast<int>(SettingRow::Count); ++i) {
    rows[i].actionValue = static_cast<int16_t>(i);
  }

  fui::ListProps list;
  list.items = rows;
  list.count = static_cast<uint16_t>(SettingRow::Count);
  // Touch-only, like the rest of this app: nothing is "selected".
  list.selectedIndex = -1;
  list.action = ActionSettingsRow;
  // Set EXPLICITLY. FONT_SLOT_SMALL is 0, so a style naming only the font is
  // indistinguishable from a default-constructed one and Screen::list quietly
  // substitutes the theme's 20px body cut -- which is how FOREHEAD shipped a
  // subtitle drawn as large as the label it was subtitling, truncated with an
  // ellipsis its cut has no glyph for. maxLines makes the style caller-owned
  // and gives a long sentence a real second line to wrap into.
  list.subtitleText.font = toybox::kSmallFont;
  list.subtitleText.maxLines = 2;
  screen.list(list);
}

// The WHY? list. Its own screen, so the play screens gain nothing and the rows
// get room to be legible -- and so this list can grow without any question
// screen changing shape.
//
// Reached only from the HIDDEN notice, and only after the report is already
// filed. That ordering is the design: one tap reports, and the reason is an
// optional second. A player who walks away here has still reported the question.
void buildReasons(toybox::Screen& screen, const ReasonModel& model) {
  chrome(screen, tr(STR_TRIVIA_WHY_Q), nullptr);
  screen.insetContent(fui::Insets{toybox::kGutter * 3, toybox::kMargin, toybox::kMargin, toybox::kMargin});

  fui::ButtonProps back;
  back.label = tr(STR_TRIVIA_NO_REASON);
  back.action = ActionCloseReason;
  back.borderEdges = fui::EdgesNone;
  screen.button(back, screen.takeBottom(toybox::kPillHeight));

  fui::ListItem rows[ReasonModel::kMax] = {};
  const int count = model.count < ReasonModel::kMax ? model.count : ReasonModel::kMax;
  for (int i = 0; i < count; ++i) {
    rows[i].label = model.label[i];
    // The row carries the reason's WIRE value, not its position. Ordering the
    // list differently, or hiding a row that does not apply, then cannot change
    // what a report means -- which it would if the handler read the index.
    rows[i].actionValue = static_cast<int16_t>(model.value[i]);
  }

  fui::ListProps list;
  list.items = rows;
  list.count = static_cast<uint16_t>(count);
  list.selectedIndex = -1;
  list.action = ActionReasonRow;
  // SET EXPLICITLY, and this is the row count's whole margin.
  //
  // The list is virtualised: list.h says only rows that fully fit are "laid
  // out, drawn, and registered for interaction" -- so a row past the bottom is
  // not clipped, it does not exist. No hit region, nothing on screen, and a
  // reason a player can never choose.
  //
  // At the theme's 62px row and a 4px gap this band takes NINE rows, and the
  // list is TEN in solo with US questions off (both conditional rows show at
  // once). Exactly one reason -- TOO EASY, the last -- would have vanished, in
  // one combination, silently. That is the screens-overflow-silently failure
  // with a one-row margin, which is the hardest size to notice.
  //
  // 52 is right on its own terms rather than as a squeeze: these rows carry a
  // label and nothing else -- no subtitle, no value, no icon -- and the theme's
  // 62 is sized for rows that do.
  //
  // MEASURED CAPACITY AT THIS HEIGHT IS kMaxReasonRows, and that constant is
  // the thing to re-derive if this number changes. The band's own height is
  // deliberately not written here: an earlier draft quoted it and was wrong by
  // 17px, which is the derived-facts-written-as-literals shape in a comment
  // rather than in code.
  list.rowHeight = 52;
  screen.list(list);
}

void buildChoice(toybox::Screen& screen, const ChoiceModel& model) {
  char score[toybox::kSlashCounterChars] = {};
  if (model.asked > 0) {
    std::snprintf(score, sizeof(score), "%d/%d", model.right, model.asked);
  }
  chrome(screen, "TRIVIA", model.asked > 0 ? score : nullptr);
  const fui::Rect body = screen.body();

  drawDifficulty(screen, static_cast<int16_t>(body.x + kMargin), static_cast<int16_t>(body.y + 18), model.difficulty);

  // The four options are anchored to the bottom and the clue takes what is
  // left, so the screen has no hole under it whatever the clue's length. A
  // fixed clue box leaves a short clue floating above a gap, and dead space at
  // the bottom is a real defect on a panel that holds its image for hours.
  const int16_t optionsHeight = static_cast<int16_t>(trivia::kOptions * 70);
  const int16_t clueTop = static_cast<int16_t>(body.y + 54);
  const int16_t clueHeight = static_cast<int16_t>(footerTop(screen) - clueTop - optionsHeight - 12);
  drawProse(screen,
            fui::Rect{static_cast<int16_t>(body.x + kMargin), clueTop, static_cast<int16_t>(body.width - kMargin * 2),
                      clueHeight},
            model.clue, fui::TextAlign::Left);

  // No question at this difficulty: the clue carries the message and there are
  // no options. Four empty boxes were still drawn under it, and they still
  // registered taps -- a hit region does not care that its label is empty, so
  // the screen offered four blank controls that scored a question that was not
  // there. Keyed on the option itself, like `answer` in the model, rather than
  // on a second flag that can disagree with it.
  if (model.option[0] != nullptr) {
    int16_t y = static_cast<int16_t>(footerTop(screen) - optionsHeight);
    for (int i = 0; i < trivia::kOptions; ++i) {
      const fui::Rect box{static_cast<int16_t>(body.x + kMargin), y, static_cast<int16_t>(body.width - kMargin * 2),
                          62};
      const bool isCorrect = model.chosen >= 0 && i == model.correct;
      const bool isWrongPick = model.chosen == i && i != model.correct;

      if (isCorrect) {
        screen.target().fill(box, fui::Paint::solid(fui::Color::Black));
      } else {
        screen.target().stroke(box, fui::Paint::solid(fui::Color::Black), static_cast<uint8_t>(isWrongPick ? 3 : 1));
      }
      drawLabel(screen, box, model.option[i] != nullptr ? model.option[i] : "", toybox::kSmallFont,
                fui::TextAlign::Center, toybox::kButtonCut, isCorrect ? fui::Color::White : fui::Color::Black);

      // The player's own pick, marked so it cannot be missed. Until now the only
      // difference was a 3px stroke against a 1px one, and a cold tester read
      // that as a leftover focus ring and trained themselves to ignore it -- so
      // when the solid box was not where they had tapped, they could not tell
      // whether they had mis-tapped, misremembered, or been scored wrongly.
      // That ambiguity is what makes someone quietly conclude they are bad at
      // trivia instead of reporting a bug. White on the correct box, which is
      // already solid black; black on any other.
      if (model.chosen == i) {
        const fui::Rect tab{static_cast<int16_t>(box.x + 5), static_cast<int16_t>(box.y + 5), 7,
                            static_cast<int16_t>(box.height - 10)};
        screen.target().fill(tab, fui::Paint::solid(isCorrect ? fui::Color::White : fui::Color::Black));
      }

      // The index MUST be passed. Frame::hit's value parameter defaults to 0,
      // so all four options registered as option 1 -- and the handler, which
      // reads value correctly, scored the top slot wherever the finger landed.
      // Solo play was decided entirely by whether the answer happened to be
      // first: 3/12 measured, which is chance. Buttons were unaffected, which
      // is why every check passed.
      if (model.chosen < 0) screen.frame().hit(box, ActionOption, static_cast<int16_t>(i));
      y = static_cast<int16_t>(y + 70);
    }
  }

  // END is present BEFORE an answer too. Solo had no way out at all: no footer
  // action, no header target, and this app is touch-only, so Back did nothing.
  // A cold tester could escape only with the HOME key, which also meant there
  // was no way to finish deliberately and see a score. One omission, not two.
  if (model.chosen >= 0) {
    drawActionTrio(screen, tr(STR_UI_NEXT_1992D5), ActionNext, tr(STR_TRIVIA_HIDE), ActionFlag, tr(STR_TRIVIA_END),
                   ActionQuit);
  } else {
    drawAsideAction(screen, tr(STR_TRIVIA_END), ActionQuit);
  }
}

}  // namespace triviaui
