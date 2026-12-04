#include "ui.h"

#include <algorithm>
#include <cstdio>

#include "../../../../lib/GfxRenderer/ChromeRegion.h"
#include "../../../components/icons/listIcons.h"
#include "battery_icon.h"
#include "core/graphics.h"
#include "core/text.h"

// Forward declarations for CrossNext system singletons exported in firmware.elf
class HalPowerManager {
 public:
  uint16_t getBatteryPercentage() const;
};
extern HalPowerManager powerManager;

class HalClock {
 public:
  bool formatTime(char* buf, size_t bufSize, bool use12Hour = false) const;
};
extern HalClock halClock;

namespace ui {

namespace {
constexpr int BORDER = 2;

constexpr int BATTERY_WIDTH = 26;
constexpr int BATTERY_HEIGHT = 16;
constexpr int BATTERY_BORDER = 2;
constexpr int BATTERY_INSET = 3;
constexpr int BATTERY_NUB_WIDTH = 3;
constexpr int BATTERY_NUB_HEIGHT = 8;
constexpr int BATTERY_TEXT_GAP = 6;

bool g_hasHeaderStatus = false;
HeaderStatus g_headerStatus{};

void drawDitherHLine(uint8_t* frame, int left, int y, int width) {
  for (int x = left; x < left + width; ++x) {
    if (((x + y) & 1) == 0) setPixel(frame, x, y, true);
  }
}

void drawHeaderBattery(uint8_t* frame, int left, int top, int height, int percent, bool charging, bool fgBlack) {
  const int bodyTop = top + (height - BATTERY_HEIGHT) / 2;
  drawRectOutline(frame, left, bodyTop, BATTERY_WIDTH, BATTERY_HEIGHT, BATTERY_BORDER, fgBlack);
  fillRect(frame, left + BATTERY_WIDTH, bodyTop + (BATTERY_HEIGHT - BATTERY_NUB_HEIGHT) / 2, BATTERY_NUB_WIDTH,
           BATTERY_NUB_HEIGHT, fgBlack);

  const int maxFill = std::max(0, BATTERY_WIDTH - BATTERY_INSET * 2);
  const int fillH = std::max(0, BATTERY_HEIGHT - BATTERY_INSET * 2);
  const int clamped = std::max(0, std::min(100, percent));
  const int fillW = charging ? maxFill : (percent < 0 ? 0 : (maxFill * clamped) / 100);
  if (fillW > 0) {
    fillRect(frame, left + BATTERY_INSET, bodyTop + BATTERY_INSET, fillW, fillH, fgBlack);
  }

  if (charging) {
    // Matches cds::paintBattery charging zigzag inverted against the battery fill.
    const int bx = left + (BATTERY_WIDTH - 10) / 2;
    const int by = bodyTop + (BATTERY_HEIGHT - 14) / 2;
    const bool boltBlack = !fgBlack;
    drawLine(frame, bx + 6, by, bx + 2, by + 7, 2, boltBlack);
    drawLine(frame, bx + 2, by + 7, bx + 7, by + 5, 2, boltBlack);
    drawLine(frame, bx + 7, by + 5, bx + 3, by + 13, 2, boltBlack);
  }
}

constexpr int BOLT_WIDTH = 14;
constexpr int BOLT_HEIGHT = 23;
constexpr uint8_t BOLT[] = {
    0xFF, 0x0F,  // ........####..
    0xFE, 0x1F,  // .......####...
    0xFE, 0x1F,  // .......####...
    0xFC, 0x3F,  // ......####....
    0xFC, 0x3F,  // ......####....
    0xF8, 0x7F,  // .....####.....
    0xF8, 0x7F,  // .....####.....
    0xF0, 0xFF,  // ....####......
    0xF0, 0xFF,  // ....####......
    0xE0, 0x07,  // ...##########.
    0xC0, 0x0F,  // ..##########..
    0xFE, 0x1F,  // .......####...
    0xFE, 0x1F,  // .......####...
    0xFC, 0x3F,  // ......####....
    0xFC, 0x3F,  // ......####....
    0xF8, 0x7F,  // .....####.....
    0xF8, 0x7F,  // .....####.....
    0xF0, 0xFF,  // ....####......
    0xF1, 0xFF,  // ....###.......
    0xE3, 0xFF,  // ...###........
    0xE7, 0xFF,  // ...##.........
    0xCF, 0xFF,  // ..##..........
    0xDF, 0xFF,  // ..#...........
};
}  // namespace

void setHeaderStatus(const HeaderStatus& status) {
  g_headerStatus = status;
  g_hasHeaderStatus = true;
}

void drawBattery(uint8_t* frame, int left, int top, int height, int percent, bool charging) {
  const int bodyTop = top + (height - BATTERY_HEIGHT) / 2;
  drawRectOutline(frame, left, bodyTop, BATTERY_WIDTH, BATTERY_HEIGHT, BATTERY_BORDER);
  fillRect(frame, left + BATTERY_WIDTH, bodyTop + (BATTERY_HEIGHT - BATTERY_NUB_HEIGHT) / 2, BATTERY_NUB_WIDTH, BATTERY_NUB_HEIGHT, true);

  const int fill = batteryFillWidth(percent, BATTERY_WIDTH - 2 * BATTERY_INSET);
  fillRect(frame, left + BATTERY_INSET, bodyTop + BATTERY_INSET, fill, BATTERY_HEIGHT - 2 * BATTERY_INSET, true);

  char label[12] = "--%";
  if (percent >= 0) snprintf(label, sizeof(label), "%d%%", percent);
  const int textLeft = left + BATTERY_WIDTH + BATTERY_NUB_WIDTH + BATTERY_TEXT_GAP;
  drawTextLeft(frame, Font::Size20, textLeft, top, height, label);

  // After the number, so the battery and number stay put when it comes and goes.
  if (charging) {
    drawIcon(frame, BOLT, BOLT_WIDTH, BOLT_HEIGHT, textLeft + textWidth(Font::Size20, label) + BATTERY_TEXT_GAP, top + (height - BOLT_HEIGHT) / 2);
  }
}

bool isInBox(int x, int y, int left, int top, int width, int height) { return x >= left && x < left + width && y >= top && y < top + height; }

void drawButton(uint8_t* frame, int left, int top, int width, int height, const char* label) {
  const bool light = chrome::lightHeader;
  const int radius = light ? PILL_RADIUS : 0;
  const int border = light ? HAIRLINE : BORDER;
  fillRoundRect(frame, left, top, width, height, radius, false);
  drawRoundRectOutline(frame, left, top, width, height, radius, border, true);
  const Font font = textWidth(Font::Size20, label) <= width - 2 * PILL_RADIUS - 8 ? Font::Size20 :
                    (textWidth(Font::Size14, label) <= width - 2 * PILL_RADIUS - 4 ? Font::Size14 : Font::Size10);
  drawTextInBox(frame, font, left, top, width, height, label, true);
}

void drawBackArrow(uint8_t* frame, int left, int cy, bool white) {
  const int x = left + 20;
  const int y = cy;
  const bool ink = !white;
  drawLine(frame, x + 16, y - 14, x, y, 4, ink);
  drawLine(frame, x, y, x + 16, y + 14, 4, ink);
  drawLine(frame, x, y, x + 28, y, 4, ink);
}

void drawHeader(uint8_t* frame, const char* title, bool hasRightButton) {
  (void)hasRightButton;
  drawBand(frame, title, nullptr, true);
}

bool isOnBack(int x, int y) {
  const int h = orientation() == Orientation::Landscape ? LANDSCAPE_BAND_HEIGHT : BAND_HEIGHT;
  return x >= 0 && x <= 80 && y >= 0 && y <= h + 8;
}

void drawWarning(uint8_t* frame, const char* text) {
  if (orientation() == Orientation::Landscape) {
    drawTextInBox(frame, Font::Size14, LANDSCAPE_WARNING_LEFT, 0, LANDSCAPE_WARNING_WIDTH, LANDSCAPE_BAND_HEIGHT, text,
                  chrome::lightHeader);
    return;
  }
  drawTextInBox(frame, Font::Size14, 0, WARNING_TOP, SCREEN_WIDTH, lineHeight(Font::Size14), text);
}

namespace {

constexpr int ROW_WIDTH = SCREEN_WIDTH - 2 * MARGIN;
constexpr int ROW_TEXT_INSET = 14;

// The cuts a title tries, largest first.
constexpr Font TITLE_CUTS[] = {Font::Size30, Font::Size20, Font::Size14};

Font largestFitting(const char* text, int width) {
  for (const Font cut : TITLE_CUTS) {
    if (textWidth(cut, text) <= width) return cut;
  }
  return Font::Size10;
}

}  // namespace

void drawTextLeft(uint8_t* frame, Font font, int left, int top, int height, const char* text, bool black) {
  const int cap = capHeight(font);
  drawText(frame, font, left, top + (height - cap) / 2 + cap, text, Align::Left, black);
}

void drawBand(uint8_t* frame, const char* title, const char* rightLabel, bool hasBack, Font labelFont) {
  const bool landscape = orientation() == Orientation::Landscape;
  const bool light = chrome::lightHeader;
  const bool fgBlack = light;
  const int width = screenWidth();
  const int height = landscape ? LANDSCAPE_BAND_HEIGHT : BAND_HEIGHT;

  chrome::headerHeight = height;

  // Header band: solid black in Classic/Framed/Carousel, crisp white with 1px dither rule in Carousel 2/Bookshelf.
  fillRect(frame, 0, 0, width, height, !light);
  if (light) {
    drawDitherHLine(frame, 0, height - 1, width);
  } else {
    fillRect(frame, 0, height + BAND_RULE_GAP, width, RULE, true);
  }

  // 1. Back button: CrossNext chevron arrow
  int left = 16;
  if (hasBack) {
    drawBackArrow(frame, 0, height / 2, !light);
    left = 72;
  }

  // 2. Status cluster on right side
  int right = width - 20;

  const int percent = g_hasHeaderStatus
                          ? g_headerStatus.percent
                          : std::max(0, std::min(100, static_cast<int>(powerManager.getBatteryPercentage())));
  const bool charging = g_hasHeaderStatus ? g_headerStatus.charging : false;
  const bool showPercent = g_hasHeaderStatus ? g_headerStatus.showPercent : true;
  const bool showWifi = g_hasHeaderStatus ? g_headerStatus.wifi : false;
  const bool showBluetooth = g_hasHeaderStatus ? g_headerStatus.bluetooth : false;
  const bool showClock = g_hasHeaderStatus ? g_headerStatus.showClock : true;
  const bool use12Hour = g_hasHeaderStatus ? g_headerStatus.use12HourClock : false;

  const int baseline = (height + capHeight(Font::Size14)) / 2;

  if (percent >= 0) {
    const int battX = right - BATTERY_WIDTH - BATTERY_NUB_WIDTH;
    drawHeaderBattery(frame, battX, 0, height, percent, charging, fgBlack);
    right = battX - BATTERY_TEXT_GAP;

    if (showPercent) {
      char pctBuf[8];
      std::snprintf(pctBuf, sizeof(pctBuf), "%d%%", std::max(0, std::min(100, percent)));
      const int pctW = textWidth(Font::Size14, pctBuf);
      drawText(frame, Font::Size14, right, baseline, pctBuf, Align::Right, fgBlack);
      right -= pctW + 10;
    }
  }

  if (showWifi) {
    const int iconY = (height - icon_wifi_24.h) / 2;
    const int iconX = right - icon_wifi_24.w;
    drawIcon(frame, icon_wifi_24.bits, icon_wifi_24.w, icon_wifi_24.h, iconX, iconY, fgBlack);
    right = iconX - 8;
  }

  if (showBluetooth) {
    const int iconY = (height - icon_bluetooth_24.h) / 2;
    const int iconX = right - icon_bluetooth_24.w;
    drawIcon(frame, icon_bluetooth_24.bits, icon_bluetooth_24.w, icon_bluetooth_24.h, iconX, iconY, fgBlack);
    right = iconX - 8;
  }

  if (showClock) {
    char clockBuf[16] = {0};
    if (halClock.formatTime(clockBuf, sizeof(clockBuf), use12Hour) && clockBuf[0] != '\0') {
      const int clkW = textWidth(Font::Size14, clockBuf);
      drawText(frame, Font::Size14, right, baseline, clockBuf, Align::Right, fgBlack);
      right -= clkW + 14;
    }
  }

  // Optional game rightLabel (e.g. "LEVEL 5", "1/64")
  if (rightLabel != nullptr && rightLabel[0] != '\0') {
    Font rFont = labelFont;
    if (textWidth(rFont, rightLabel) > 160) rFont = Font::Size14;
    const int rBase = (height + capHeight(rFont)) / 2;
    const int rW = textWidth(rFont, rightLabel);
    drawText(frame, rFont, right, rBase, rightLabel, Align::Right, fgBlack);
    right -= rW + 14;
  }

  if (landscape && right > LANDSCAPE_WARNING_LEFT - GAP) {
    right = LANDSCAPE_WARNING_LEFT - GAP;
  }

  // 3. Title typography
  const int availTitleWidth = right - left;
  if (availTitleWidth > 0 && title != nullptr && title[0] != '\0') {
    const Font tFont = largestFitting(title, availTitleWidth);
    drawTextLeft(frame, tFont, left, 0, height, title, fgBlack);
  }
}

void drawPill(uint8_t* frame, int left, int top, int width, const char* label, bool filled, int height) {
  const bool light = chrome::lightHeader;
  const int radius = light ? PILL_RADIUS : 0;
  const int border = light ? HAIRLINE : RULE;
  if (filled) {
    fillRoundRect(frame, left, top, width, height, radius, true);
  } else {
    fillRoundRect(frame, left, top, width, height, radius, false);
    drawRoundRectOutline(frame, left, top, width, height, radius, border, true);
  }
  const Font font = textWidth(Font::Size20, label) <= width - 2 * PILL_RADIUS - 8 ? Font::Size20 :
                    (textWidth(Font::Size14, label) <= width - 2 * PILL_RADIUS - 4 ? Font::Size14 : Font::Size10);
  drawTextInBox(frame, font, left, top, width, height, label, !filled);
}

void drawDimmedPill(uint8_t* frame, int left, int top, int width, const char* label, int height) {
  const int R = chrome::lightHeader ? PILL_RADIUS : 0;
  fillRoundRect(frame, left, top, width, height, R, false);
  fillDitherRoundRect(frame, left, top, width, height, R);
  drawRoundRectOutline(frame, left, top, width, height, R, HAIRLINE, true);
  const Font font = textWidth(Font::Size20, label) <= width - 2 * PILL_RADIUS - 8 ? Font::Size20 :
                    (textWidth(Font::Size14, label) <= width - 2 * PILL_RADIUS - 4 ? Font::Size14 : Font::Size10);
  drawTextInBox(frame, font, left, top, width, height, label, true);
}

void drawRow(uint8_t* frame, int top, const char* label, const uint8_t* icon, int height) {
  const bool light = chrome::lightHeader;
  if (light) {
    fillRect(frame, MARGIN, top, ROW_WIDTH, height, false);
    drawDitherHLine(frame, MARGIN, top + height - 1, ROW_WIDTH);
  } else {
    fillRect(frame, MARGIN, top, ROW_WIDTH, height, false);
    drawRectOutline(frame, MARGIN, top, ROW_WIDTH, height, HAIRLINE, true);
  }
  drawTextLeft(frame, Font::Size20, MARGIN + ROW_TEXT_INSET, top, height, label, true);
  if (icon != nullptr) {
    drawIcon(frame, icon, ICON_SIZE, ICON_SIZE, MARGIN + ROW_WIDTH - ROW_TEXT_INSET - ICON_SIZE, top + (height - ICON_SIZE) / 2, true);
  }
}

}  // namespace ui
