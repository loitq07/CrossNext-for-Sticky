#pragma once

#include <FreeInkUI.h>
#include <FreeInkUIIcon.h>

#include <algorithm>
#include <cstdint>

#include "../../../lib/GfxRenderer/ChromeRegion.h"
#include "../../components/icons/readerToolbarIcons.h"
#include "../../components/icons/search24.h"

namespace readertext {
namespace fui = freeink::ui;

struct ProgressToolbarModel {
  const char* chapterTitle = nullptr;
  const char* pageInfo = nullptr;
  const char* backToLabel = nullptr;
  int progressPermille = 0;   // 0..1000 current/preview thumb position
  int originPermille = -1;    // 0..1000 starting position marker dot (-1 = hidden)
  int activeTool = -1;        // -1 = none, 0 = Contents, 1 = Text, 2 = More, 3 = Search
  bool prevChapterEnabled = true;
  bool nextChapterEnabled = true;
  bool contentsAvailable = true;
  bool searchAvailable = false;
};

struct ProgressToolbarActions {
  fui::ActionId dismiss = 1;
  fui::ActionId tool = 2;
  fui::ActionId prevChapter = 3;
  fui::ActionId nextChapter = 4;
  fui::ActionId scrub = 5;
  fui::ActionId backToOrigin = 8;
  fui::ActionId search = 9;
};

template <typename Screen>
void buildProgressToolbar(Screen& screen, const ProgressToolbarModel& model, const ProgressToolbarActions& actions) {
  const auto& tokens = screen.theme();
  const int16_t metaH = std::max<int16_t>(30, static_cast<int16_t>(screen.target().lineHeight(tokens.smallText.font) + 6));
  constexpr int16_t kTopPad = 10;
  constexpr int16_t kScrubRowH = 44;
  constexpr int16_t kGapAfterMeta = 6;
  constexpr int16_t kGapAfterScrub = 4;
  constexpr int16_t kToolRowH = 48;
  constexpr int16_t kBottomPad = 8;
  const int16_t contentH =
      static_cast<int16_t>(kTopPad + metaH + kGapAfterMeta + kScrubRowH + kGapAfterScrub + kToolRowH + kBottomPad);

  fui::SheetProps sheetProps;
  sheetProps.anchor = fui::SheetEdge::Bottom;
  sheetProps.dismissAction = actions.dismiss;
  sheetProps.ruleWidth = chrome::lightHeader ? 1 : 2;
  sheetProps.radius = 0;
  sheetProps.grabberWidth = 0;
  sheetProps.grabberHeight = 0;
  sheetProps.grabberMargin = 0;
  sheetProps.grabberInset = 0;
  screen.sheet(sheetProps, contentH);
  screen.insetContent(fui::Insets{0, tokens.spaceLg, 0, tokens.spaceLg});
  screen.spacer(kTopPad);

  const fui::Paint ink = fui::Paint::solid(fui::Color::Black);
  const fui::Paint paper = fui::Paint::solid(fui::Color::White);
  const fui::Paint disabledInk = fui::Paint::dither(fui::Color::DarkGray);

  // Row 1: Page/progress readout + optional "Back to page X" / "Back to X%" link.
  const fui::Rect metaLine = screen.takeTop(metaH, kGapAfterMeta);
  const int16_t sheetTop = static_cast<int16_t>(metaLine.y - kTopPad);
  {
    fui::TextStyle infoStyle = tokens.smallText;
    infoStyle.align = fui::TextAlign::Center;
    infoStyle.maxLines = 1;
    fui::TextStyle backStyle = tokens.smallText;
    backStyle.bold = true;
    backStyle.align = fui::TextAlign::Right;
    backStyle.maxLines = 1;

    const bool hasBack = model.backToLabel && model.backToLabel[0];
    const int16_t backW =
        hasBack ? screen.target().measureText(backStyle.font, model.backToLabel, backStyle).width : 0;
    const int16_t infoW =
        model.pageInfo ? screen.target().measureText(infoStyle.font, model.pageInfo, infoStyle).width : 0;

    if (hasBack) {
      const int16_t gap = tokens.spaceMd;
      const int16_t centeredRight = static_cast<int16_t>(metaLine.x + (metaLine.width + infoW) / 2);
      const int16_t backLeft = static_cast<int16_t>(metaLine.right() - backW);
      if (model.pageInfo) {
        if (centeredRight + gap <= backLeft) {
          screen.target().text(metaLine, model.pageInfo, infoStyle);
        } else {
          infoStyle.align = fui::TextAlign::Left;
          const int16_t leftW = static_cast<int16_t>(std::max<int>(0, backLeft - gap - metaLine.x));
          if (leftW > 0) {
            screen.target().text(fui::Rect{metaLine.x, metaLine.y, leftW, metaLine.height}, model.pageInfo, infoStyle);
          }
        }
      }
      screen.target().text(metaLine, model.backToLabel, backStyle);
      const int16_t hitW = std::max<int16_t>(static_cast<int16_t>(backW + 16), 48);
      const int16_t hitX = std::max<int16_t>(metaLine.x, static_cast<int16_t>(metaLine.right() - hitW));
      const int16_t hitH = std::min<int16_t>(44, static_cast<int16_t>(kTopPad + metaH + kGapAfterMeta));
      screen.frame().hit(fui::Rect{hitX, sheetTop, static_cast<int16_t>(metaLine.right() - hitX), hitH},
                         actions.backToOrigin, 0, fui::InputTouch);
    } else if (model.pageInfo) {
      screen.target().text(metaLine, model.pageInfo, infoStyle);
    }
  }

  // Row 2: |< [track + fill + origin dot + ringed thumb] >|
  const fui::Rect band = screen.takeTop(kScrubRowH, kGapAfterScrub);
  {
    constexpr int16_t kChapterBtnW = 44;
    constexpr int16_t kScrubGap = 14;

    const fui::Rect prevRect{band.x, band.y, kChapterBtnW, band.height};
    {
      const fui::Paint p = model.prevChapterEnabled ? ink : disabledInk;
      const int16_t cx = static_cast<int16_t>(prevRect.x + prevRect.width / 2);
      const int16_t cy = static_cast<int16_t>(prevRect.y + prevRect.height / 2);
      screen.target().fill(fui::Rect{static_cast<int16_t>(cx - 7), static_cast<int16_t>(cy - 7), 2, 14}, p);
      screen.target().triangle(fui::Point{static_cast<int16_t>(cx - 4), cy},
                               fui::Point{static_cast<int16_t>(cx + 6), static_cast<int16_t>(cy - 7)},
                               fui::Point{static_cast<int16_t>(cx + 6), static_cast<int16_t>(cy + 7)}, p);
      if (model.prevChapterEnabled) {
        screen.frame().hit(prevRect, actions.prevChapter, 0, fui::InputTouch);
      }
    }

    const fui::Rect nextRect{static_cast<int16_t>(band.right() - kChapterBtnW), band.y, kChapterBtnW, band.height};
    {
      const fui::Paint p = model.nextChapterEnabled ? ink : disabledInk;
      const int16_t cx = static_cast<int16_t>(nextRect.x + nextRect.width / 2);
      const int16_t cy = static_cast<int16_t>(nextRect.y + nextRect.height / 2);
      screen.target().triangle(fui::Point{static_cast<int16_t>(cx + 4), cy},
                               fui::Point{static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy - 7)},
                               fui::Point{static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy + 7)}, p);
      screen.target().fill(fui::Rect{static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 7), 2, 14}, p);
      if (model.nextChapterEnabled) {
        screen.frame().hit(nextRect, actions.nextChapter, 0, fui::InputTouch);
      }
    }

    const int16_t trackX = static_cast<int16_t>(band.x + kChapterBtnW + kScrubGap);
    const int16_t trackW = static_cast<int16_t>(band.width - 2 * (kChapterBtnW + kScrubGap));
    if (trackW > 4) {
      const int16_t trackY = static_cast<int16_t>(band.y + band.height / 2);
      const int permille = std::clamp(model.progressPermille, 0, 1000);
      const int16_t knobX = static_cast<int16_t>(trackX + (static_cast<int32_t>(trackW - 1) * permille) / 1000);

      // Thin baseline track across the entire slider.
      screen.target().fill(fui::Rect{trackX, trackY, trackW, 1}, ink);
      // Thick filled progress bar up to the current position.
      if (knobX > trackX) {
        screen.target().fill(
            fui::Rect{trackX, static_cast<int16_t>(trackY - 1), static_cast<int16_t>(knobX - trackX), 3}, ink);
      }
      // Small black dot marking the starting position when navigated away.
      if (model.originPermille >= 0) {
        const int origP = std::clamp(model.originPermille, 0, 1000);
        const int16_t origX = static_cast<int16_t>(trackX + (static_cast<int32_t>(trackW - 1) * origP) / 1000);
        constexpr int16_t kOriginRadius = 4;
        constexpr int16_t kOriginDiameter = 2 * kOriginRadius + 1;
        screen.target().fill(fui::Rect{static_cast<int16_t>(origX - kOriginRadius),
                                       static_cast<int16_t>(trackY - kOriginRadius), kOriginDiameter, kOriginDiameter},
                             ink, static_cast<uint8_t>(kOriginRadius));
      }
      // Double-ringed circular thumb at the current/scrubbed position.
      constexpr int16_t kKnobOuterR = 11;
      constexpr int16_t kKnobOuterD = 2 * kKnobOuterR + 1;
      constexpr int16_t kKnobInnerR = 7;
      constexpr int16_t kKnobInnerD = 2 * kKnobInnerR + 1;
      screen.target().fill(fui::Rect{static_cast<int16_t>(knobX - kKnobOuterR),
                                     static_cast<int16_t>(trackY - kKnobOuterR), kKnobOuterD, kKnobOuterD},
                           paper, static_cast<uint8_t>(kKnobOuterR));
      screen.target().stroke(fui::Rect{static_cast<int16_t>(knobX - kKnobOuterR),
                                       static_cast<int16_t>(trackY - kKnobOuterR), kKnobOuterD, kKnobOuterD},
                             ink, 2, static_cast<uint8_t>(kKnobOuterR));
      screen.target().stroke(fui::Rect{static_cast<int16_t>(knobX - kKnobInnerR),
                                       static_cast<int16_t>(trackY - kKnobInnerR), kKnobInnerD, kKnobInnerD},
                             ink, 1, static_cast<uint8_t>(kKnobInnerR));

      screen.frame().hit(fui::Rect{trackX, band.y, trackW, band.height}, actions.scrub, 0,
                         fui::InputTouch | fui::InputDrag);
    }
  }

  // Row 3: [≡ Chapter Title] ... [Aa] [Search] [...]
  const fui::Rect bottomRow = screen.takeTop(kToolRowH, 0);
  {
    constexpr int16_t kIconBtnW = 44;
    constexpr int16_t kIconGap = 4;

    int16_t rightEdge = bottomRow.right();
    const auto placeIcon = [&](const freeink::Icon& icon, const fui::ActionId action, const int16_t value,
                               const int toolId) {
      const fui::Rect r{static_cast<int16_t>(rightEdge - kIconBtnW), bottomRow.y, kIconBtnW, bottomRow.height};
      rightEdge = static_cast<int16_t>(r.x - kIconGap);
      if (model.activeTool == toolId) {
        screen.target().stroke(r.inset(fui::Insets{4, 2, 4, 2}), ink, 2, tokens.controlRadius);
      }
      const fui::Rect iconRect{static_cast<int16_t>(r.x + (r.width - 24) / 2),
                               static_cast<int16_t>(r.y + (r.height - 24) / 2), 24, 24};
      screen.target().bitmap(iconRect, fui::bitmapFromIcon(icon), fui::BitmapMode::Center);
      screen.frame().hit(r, action, value, fui::InputTouch);
    };

    placeIcon(icon_reader_more_24, actions.tool, 2, 2);
    if (model.searchAvailable) {
      placeIcon(Search24Icon, actions.search, 0, 3);
    }
    placeIcon(icon_reader_text_24, actions.tool, 1, 1);

    const int16_t tocW = static_cast<int16_t>(std::max<int>(0, rightEdge - bottomRow.x - kIconGap));
    if (tocW >= 44) {
      const fui::Rect tocRect{bottomRow.x, bottomRow.y, tocW, bottomRow.height};
      if (model.activeTool == 0) {
        screen.target().stroke(tocRect.inset(fui::Insets{4, 0, 4, 0}), ink, 2, tokens.controlRadius);
      }
      int16_t textX = tocRect.x;
      if (model.contentsAvailable) {
        const int16_t iconPad = model.activeTool == 0 ? 6 : 0;
        const fui::Rect tocIconRect{static_cast<int16_t>(tocRect.x + iconPad),
                                    static_cast<int16_t>(tocRect.y + (tocRect.height - 24) / 2), 24, 24};
        screen.target().bitmap(tocIconRect, fui::bitmapFromIcon(icon_reader_contents_24), fui::BitmapMode::Center);
        textX = static_cast<int16_t>(tocIconRect.right() + 8);
      } else if (model.activeTool == 0) {
        textX = static_cast<int16_t>(tocRect.x + 8);
      }
      if (model.chapterTitle && model.chapterTitle[0]) {
        fui::TextStyle chStyle = tokens.smallText;
        chStyle.bold = true;
        chStyle.maxLines = 1;
        const int16_t textW = static_cast<int16_t>(std::max<int>(0, tocRect.right() - textX - 4));
        if (textW > 0) {
          screen.target().text(fui::Rect{textX, tocRect.y, textW, tocRect.height}, model.chapterTitle, chStyle);
        }
      }
      if (model.contentsAvailable) {
        screen.frame().hit(tocRect, actions.tool, 0, fui::InputTouch);
      }
    }
  }
}

}  // namespace readertext
