#pragma once

#include <FreeInkUI.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "FitText.h"
#include "LightUi.h"
#include "PixelMenu.h"

namespace profileui {
namespace fui = freeink::ui;

struct TileInfo {
  const char* name = nullptr;
  bool active = false;
  bool locked = false;
};

inline size_t utf8CharLen(unsigned char c) {
  if (c < 0x80) return 1;
  if ((c & 0xE0) == 0xC0) return 2;
  if ((c & 0xF0) == 0xE0) return 3;
  if ((c & 0xF8) == 0xF0) return 4;
  return 1;
}

inline void extractInitials(const char* name, char* out, size_t outSize) {
  if (!out || outSize < 2) return;
  out[0] = '\0';
  if (!name) {
    std::snprintf(out, outSize, "?");
    return;
  }
  const char* p = name;
  size_t written = 0;
  int words = 0;
  while (*p && words < 2) {
    while (*p == ' ' || *p == '\t') ++p;
    if (!*p) break;
    const size_t len = utf8CharLen(static_cast<unsigned char>(*p));
    size_t actual = 0;
    while (actual < len && p[actual] != '\0') ++actual;
    if (actual == 0 || written + actual >= outSize) break;
    if (actual == 1 && p[0] >= 'a' && p[0] <= 'z') {
      out[written++] = static_cast<char>(p[0] - ('a' - 'A'));
    } else {
      std::memcpy(out + written, p, actual);
      written += actual;
    }
    ++words;
    p += actual;
    while (*p && *p != ' ' && *p != '\t') {
      const size_t step = utf8CharLen(static_cast<unsigned char>(*p));
      size_t skip = 0;
      while (skip < step && p[skip] != '\0') ++skip;
      p += skip;
    }
  }
  out[written] = '\0';
  if (written == 0) std::snprintf(out, outSize, "?");
}

inline void drawCenteredText(fui::DrawTarget& target, fui::Rect box, const char* text, fui::FontId font,
                             fui::Color color, bool bold) {
  if (!text || !*text || box.empty()) return;
  fui::TextStyle style;
  style.font = font;
  style.color = color;
  style.align = fui::TextAlign::Center;
  style.bold = bold;
  style.maxLines = 1;
  const auto bounds = target.inkBounds(font, text, style);
  fui::Rect shifted = box;
  if (bounds.height > 0) {
    shifted.y = box.y + (box.height - bounds.height) / 2 - bounds.y;
    shifted.height = target.lineHeight(font);
  }
  target.text(shifted, text, style);
}

inline void drawPadlockBadge(fui::DrawTarget& target, int rightX, int bottomY) {
  constexpr int kBadge = 18;
  const auto badge = fui::makeRect(rightX - kBadge, bottomY - kBadge, kBadge, kBadge);
  target.fill(badge, lightui::paper, 4);
  target.stroke(badge, lightui::ink, 1, 4);
  // Crisp vector padlock inside badge
  const auto shackle = fui::makeRect(badge.x + 5, badge.y + 3, 8, 6);
  target.stroke(shackle, lightui::ink, 1, 3);
  const auto body = fui::makeRect(badge.x + 4, badge.y + 8, 10, 7);
  target.fill(body, lightui::ink, 1);
  target.fill(fui::makeRect(badge.x + 8, badge.y + 10, 2, 3), lightui::paper);
}

inline void drawAvatar(fui::DrawTarget& target, fui::Rect box, const char* name, bool active, bool locked,
                       bool focused, fui::FontId font, bool showLockBadge = true) {
  const uint8_t radius =
      static_cast<uint8_t>(chrome::lightHeader ? std::min<int>(10, box.width / 6) : std::min<int>(4, box.width / 10));
  if (focused) {
    const auto ring = fui::makeRect(box.x - 4, box.y - 4, box.width + 8, box.height + 8);
    target.fill(ring, lightui::paper, static_cast<uint8_t>(radius + 2));
    target.stroke(ring, lightui::ink, 2, static_cast<uint8_t>(radius + 2));
  }
  if (active) {
    target.fill(box, lightui::ink, radius);
  } else {
    target.fill(box, lightui::paper, radius);
    target.stroke(box, lightui::ink, chrome::lightHeader ? 1 : pixelui::kBorder, radius);
  }
  char initials[12]{};
  extractInitials(name, initials, sizeof(initials));
  drawCenteredText(target, box, initials, font, active ? fui::Color::White : fui::Color::Black, true);
  if (locked && showLockBadge && box.width >= 44) {
    drawPadlockBadge(target, box.right() + 2, box.bottom() + 2);
  }
}

struct GridLayout {
  int cols = 1;
  int rows = 1;
  int cardW = 0;
  int cardH = 0;
  int avatarSize = 0;
  int colGap = 12;
  int rowGap = 12;
};

inline GridLayout computeGrid(int count, int availW, int availH, bool compact) {
  GridLayout g;
  if (count <= 0) count = 1;
  const bool wide = availW > availH;
  if (count <= 4) {
    g.cols = count;
  } else if (count <= 6 && !wide) {
    g.cols = 3;
  } else if (wide && count == 5) {
    g.cols = 5;
  } else {
    g.cols = 4;
  }
  g.rows = (count + g.cols - 1) / g.cols;
  g.colGap = wide ? 14 : (g.cols >= 4 ? 8 : 12);
  g.rowGap = compact ? 8 : (g.rows > 1 ? 12 : 8);

  const int maxCardW = (availW - g.colGap * (g.cols - 1)) / g.cols;
  const int maxCardH = (availH - g.rowGap * (g.rows - 1)) / g.rows;
  const int preferredW = compact ? 104 : (g.cols <= 3 ? 132 : 106);
  g.cardW = std::max(68, std::min(maxCardW, preferredW));

  const int labelReserve = compact ? 28 : 42;
  const int maxAvByW = g.cardW - 10;
  const int maxAvByH = maxCardH - labelReserve - 6;
  const int maxAvCap = compact ? 58 : (g.rows == 1 ? 84 : 70);
  g.avatarSize = std::max(38, std::min({maxAvByW, maxAvByH, maxAvCap}));
  g.cardH = std::min(maxCardH, g.avatarSize + labelReserve + 6);
  return g;
}

template <typename Screen>
void drawManageButton(Screen& screen, fui::Rect box, const char* label, fui::ActionId action, bool focused) {
  if (box.empty() || !label || !*label) return;
  const uint8_t r = lightui::radius();
  if (focused) {
    screen.target().fill(box, lightui::ink, r);
  } else {
    screen.target().fill(box, lightui::paper, r);
    screen.target().stroke(box, lightui::ink, chrome::lightHeader ? 1 : pixelui::kBorder, r);
  }
  fui::TextStyle style;
  style.font = pixelui::kSmall;
  style.color = focused ? fui::Color::White : fui::Color::Black;
  style.align = fui::TextAlign::Center;
  style.maxLines = 1;
  fittext::draw(screen.target(), box.inset({2, 6, 2, 6}), label, style, 1);
  screen.frame().hit(box, action, 0, fui::InputTouch);
}

template <typename Screen>
int drawProfileGrid(Screen& screen, fui::Rect area, const TileInfo* items, int count, int focusedIndex,
                    fui::ActionId pickAction, bool compact = false) {
  if (!items || count <= 0 || area.empty()) return area.y;
  const auto g = computeGrid(count, area.width, area.height, compact);
  const int totalGridH = g.rows * g.cardH + (g.rows - 1) * g.rowGap;
  const int startY = area.y + std::max(0, (int(area.height) - totalGridH) / 2);

  const fui::FontId avatarFont = g.avatarSize >= 60 ? pixelui::kTitle : pixelui::kBody;
  int maxBottom = startY;

  for (int row = 0; row < g.rows; ++row) {
    const int firstInRow = row * g.cols;
    const int inRow = std::min(g.cols, count - firstInRow);
    const int rowW = inRow * g.cardW + (inRow - 1) * g.colGap;
    const int rowX = area.x + std::max(0, (int(area.width) - rowW) / 2);
    const int rowY = startY + row * (g.cardH + g.rowGap);

    for (int col = 0; col < inRow; ++col) {
      const int idx = firstInRow + col;
      const auto& item = items[idx];
      const auto card = fui::makeRect(rowX + col * (g.cardW + g.colGap), rowY, g.cardW, g.cardH);
      const auto avatar = fui::makeRect(card.x + (card.width - g.avatarSize) / 2, card.y + 4, g.avatarSize, g.avatarSize);
      const bool focused = (focusedIndex == idx);

      drawAvatar(screen.target(), avatar, item.name, item.active, item.locked, focused, avatarFont, true);

      const int nameTop = avatar.bottom() + 6;
      const int availLabelH = std::max(18, int(card.bottom()) - nameTop);
      const bool showActiveTag = item.active && availLabelH >= 34;
      const int nameH = showActiveTag ? availLabelH - 15 : availLabelH;
      const auto nameBox = fui::makeRect(card.x + 2, nameTop, card.width - 4, nameH);

      fui::TextStyle nameStyle;
      nameStyle.font = compact ? fui::HEADER_CLOCK_FONT : pixelui::kSmall;
      nameStyle.color = fui::Color::Black;
      nameStyle.align = fui::TextAlign::Center;
      nameStyle.bold = item.active;
      nameStyle.maxLines = 1;
      fittext::draw(screen.target(), nameBox, item.name ? item.name : "", nameStyle, showActiveTag ? 1 : 2);

      if (showActiveTag) {
        const auto activeBox = fui::makeRect(card.x + 2, nameBox.bottom() + 1, card.width - 4, 14);
        fui::TextStyle activeStyle;
        activeStyle.font = 3;
        activeStyle.color = fui::Color::Black;
        activeStyle.align = fui::TextAlign::Center;
        activeStyle.maxLines = 1;
        fittext::draw(screen.target(), activeBox, tr(STR_PROFILE_ACTIVE), activeStyle, 1);
      }

      screen.frame().hit(card, pickAction, static_cast<int16_t>(idx), fui::InputTouch);
      maxBottom = std::max<int>(maxBottom, card.bottom());
    }
  }
  return maxBottom;
}

}  // namespace profileui
