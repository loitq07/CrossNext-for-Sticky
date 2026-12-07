#pragma once

#include <FreeInkUIIcon.h>
#include <I18n.h>

#include <algorithm>

#include "../ui/FitText.h"
#include "../ui/LightUi.h"
#include "../ui/PixelMenu.h"
#include "../ui/ProfileCardGrid.h"
#include "../ui/SettingsOptionIcons.h"

namespace powermenu {
namespace fui = freeink::ui;

enum : fui::ActionId {
  ActionProfile = 1,
  ActionManage = 2,
  ActionPower = 3,
};

template <typename Screen>
void build(Screen& screen, const profileui::TileInfo* profiles, int profileCount, int focusIndex, bool buttonFocus) {
  pixelui::begin(screen, pixelui::kPageReserve);
  const auto area = screen.body();
  if (area.empty()) return;

  const bool wide = area.width > area.height;
  const int shownProfiles = std::max(0, profileCount);
  const int focused = buttonFocus ? focusIndex : -1;

  // Reserve space for the lower Power Actions section first so both sections
  // stay balanced and never overlap on 480x800 portrait or 800x480 landscape.
  const int powerHeadingH = 26;
  const int powerRowH = 62;
  const int powerBlockH = wide ? (powerHeadingH + 6 + 66) : (powerHeadingH + 6 + 3 * powerRowH);
  const int dividerGap = wide ? 14 : 20;
  const int upperTotalH = std::max(130, int(area.height) - powerBlockH - dividerGap);

  // --- Upper Section: Netflix-style Profile Switcher ---
  const int headerH = 36;
  const auto headerRect = fui::makeRect(area.x, area.y, area.width, headerH);
  const int manageW = std::min<int>(120, area.width / 3);
  const auto titleRect = fui::makeRect(headerRect.x, headerRect.y, headerRect.width - manageW - 10, headerH);
  fui::TextStyle secStyle;
  secStyle.font = pixelui::kBody;
  secStyle.color = fui::Color::Black;
  secStyle.bold = true;
  secStyle.maxLines = 1;
  fittext::draw(screen.target(), titleRect, tr(STR_PROFILE_WHO_READING), secStyle, 1);

  const auto manageRect = fui::makeRect(headerRect.right() - manageW, headerRect.y + 2, manageW, headerH - 4);
  profileui::drawManageButton(screen, manageRect, tr(STR_PROFILE_MANAGE_SHORT), ActionManage,
                              focused == shownProfiles);

  const auto gridArea = fui::makeRect(area.x, headerRect.bottom() + 6, area.width,
                                      std::max(80, upperTotalH - headerH - 6));
  const int gridBottom =
      profileui::drawProfileGrid(screen, gridArea, profiles, shownProfiles, focused, ActionProfile, wide);

  // --- Divider between Sections ---
  const int naturalPowerY = std::min<int>(area.bottom() - powerBlockH,
                                          std::max<int>(area.y + upperTotalH + dividerGap / 2,
                                                        gridBottom + (wide ? 12 : 18)));
  const int dividerY = naturalPowerY - dividerGap / 2;
  screen.target().fill(fui::makeRect(area.x, dividerY, area.width, chrome::lightHeader ? 1 : pixelui::kBorder),
                       chrome::lightHeader ? lightui::rule : lightui::ink);

  // --- Lower Section: Power Actions (Sleep, Power Off, Restart) ---
  const auto powerTitleRect = fui::makeRect(area.x, naturalPowerY, area.width, powerHeadingH);
  fui::TextStyle powerSecStyle;
  powerSecStyle.font = pixelui::kSmall;
  powerSecStyle.color = fui::Color::Black;
  powerSecStyle.bold = true;
  powerSecStyle.maxLines = 1;
  fittext::draw(screen.target(), powerTitleRect, tr(STR_POWER_MENU), powerSecStyle, 1);

  static constexpr StrId kPowerLabels[3] = {StrId::STR_POWER_SLEEP, StrId::STR_POWER_OFF, StrId::STR_POWER_RESTART};
  static constexpr freeink::Icon kMoon{64, 64, 32, settingsicons::QuickMoonBits};
  static constexpr freeink::Icon kPower{64, 64, 32, settingsicons::QuickPowerBits};
  static constexpr freeink::Icon kRefresh{64, 64, 32, settingsicons::QuickRefreshBits};
  static constexpr const freeink::Icon* kPowerIcons[3] = {&kMoon, &kPower, &kRefresh};

  const int powerTop = powerTitleRect.bottom() + 6;
  const int powerFocusBase = shownProfiles + 1;

  if (wide) {
    const int gap = 12;
    const int btnW = (area.width - 2 * gap) / 3;
    const int btnH = std::max(54, int(area.bottom()) - powerTop);
    const int clampedH = std::min(68, btnH);
    const uint8_t r = lightui::radius();
    for (int n = 0; n < 3; ++n) {
      const auto btnRect = fui::makeRect(area.x + n * (btnW + gap), powerTop, btnW, clampedH);
      const bool rowFocused = (focused == powerFocusBase + n);
      if (rowFocused) {
        screen.target().fill(btnRect, lightui::ink, r);
      } else {
        screen.target().fill(btnRect, lightui::paper, r);
        screen.target().stroke(btnRect, lightui::ink, chrome::lightHeader ? 1 : pixelui::kBorder, r);
      }
      const auto iconSize = 26;
      const auto glyph = fui::makeRect(btnRect.x + 12, btnRect.y + (btnRect.height - iconSize) / 2, iconSize, iconSize);
      const auto fgPaint = rowFocused ? lightui::paper : lightui::ink;
      screen.target().bitmap(glyph, fui::bitmapFromIcon(*kPowerIcons[n]), fui::BitmapMode::Contain, fgPaint);
      fui::TextStyle labelStyle;
      labelStyle.font = pixelui::kSmall;
      labelStyle.color = rowFocused ? fui::Color::White : fui::Color::Black;
      labelStyle.bold = true;
      labelStyle.align = fui::TextAlign::Left;
      labelStyle.maxLines = 1;
      const auto textRect =
          fui::makeRect(glyph.right() + 8, btnRect.y + 4, btnRect.right() - glyph.right() - 16, btnRect.height - 8);
      fittext::draw(screen.target(), textRect, I18N.get(kPowerLabels[n]), labelStyle, 1);
      screen.frame().hit(btnRect, ActionPower, static_cast<int16_t>(n + 1), fui::InputTouch);
    }
    return;
  }

  // Portrait: crisp framed 3-row list matching CrossNext's Power Menu card
  const auto cardRect = fui::makeRect(area.x, powerTop, area.width, 3 * powerRowH);
  const uint8_t r = lightui::radius();
  screen.target().fill(cardRect, lightui::paper, r);
  for (int n = 0; n < 3; ++n) {
    const auto rowRect = fui::makeRect(cardRect.x, cardRect.y + n * powerRowH, cardRect.width, powerRowH);
    const bool rowFocused = (focused == powerFocusBase + n);
    if (rowFocused) {
      screen.target().fill(rowRect.inset({1, 1, 1, 1}), lightui::ink, r > 1 ? static_cast<uint8_t>(r - 1) : 0);
    }
    if (n > 0) {
      screen.target().fill(fui::makeRect(cardRect.x, rowRect.y, cardRect.width, 1),
                           chrome::lightHeader ? lightui::rule : lightui::ink);
    }
    const int iconSize = 30;
    const auto glyph = fui::makeRect(rowRect.x + 16, rowRect.y + (rowRect.height - iconSize) / 2, iconSize, iconSize);
    screen.target().bitmap(glyph, fui::bitmapFromIcon(*kPowerIcons[n]), fui::BitmapMode::Contain,
                           rowFocused ? lightui::paper : lightui::ink);
    fui::TextStyle labelStyle;
    labelStyle.font = pixelui::kBody;
    labelStyle.color = rowFocused ? fui::Color::White : fui::Color::Black;
    labelStyle.align = fui::TextAlign::Left;
    labelStyle.maxLines = 1;
    const auto textRect =
        fui::makeRect(glyph.right() + 14, rowRect.y + 4, rowRect.right() - glyph.right() - 26, rowRect.height - 8);
    fittext::draw(screen.target(), textRect, I18N.get(kPowerLabels[n]), labelStyle, 1);
    screen.frame().hit(rowRect, ActionPower, static_cast<int16_t>(n + 1), fui::InputTouch);
  }
  screen.target().stroke(cardRect, lightui::ink, chrome::lightHeader ? 1 : pixelui::kBorder, r);
}

}  // namespace powermenu
