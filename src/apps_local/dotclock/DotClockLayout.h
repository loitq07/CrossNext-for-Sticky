#pragma once

// Dot-matrix sleep clock: pure layout. No renderer, clock, battery or sensor in
// here -- compose() turns a Model into dots and hands each one to a Sink, so the
// geometry can be checked without the panel.
//
// The artwork is laid out on a 480x800 canvas and scaled to the screen:
//
//     11.12          [bat] 100%        <- date + battery above
//
//     two 5x7 digit rows (hh / mm); unlit dots stay as ghosts
//
//     27.5C          [drop] 62%        <- temperature + humidity below
//
// Values are left aligned; only the right column carries an icon.
//
// Sink: void dot(int cx, int cy, int diameter, bool ghost) const

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace dotclock {

struct Model {
  char hh[3] = "--";    // two characters, ' ' leaves the digit blank (12-hour mode)
  char mm[3] = "--";
  char date[8] = "";    // "11.12"; empty hides the date
  int battery = -1;     // percent; <0 hides it
  bool climate = false;
  char temp[10] = "";   // "27.5^C" / "81.5^F"; '^' is the degree sign
  char humidity[6] = "";  // "62%"
};

inline constexpr int kCanvasW = 480;
inline constexpr int kCanvasH = 800;

// 5x7 glyphs, one string per row, '1' = lit dot.
inline const char* const* glyph(const char c) {
  static const char* const kBlank[7] = {"00000", "00000", "00000", "00000", "00000", "00000", "00000"};
  static const char* const kDigits[10][7] = {
      {"01110", "10001", "10011", "10101", "11001", "10001", "01110"},
      {"00100", "01100", "00100", "00100", "00100", "00100", "01110"},
      {"01110", "10001", "00001", "00010", "00100", "01000", "11111"},
      {"11110", "00001", "00001", "01110", "00001", "00001", "11110"},
      {"00010", "00110", "01010", "10010", "11111", "00010", "00010"},
      {"11111", "10000", "11110", "00001", "00001", "10001", "01110"},
      {"00110", "01000", "10000", "11110", "10001", "10001", "01110"},
      {"11111", "00001", "00010", "00100", "01000", "01000", "01000"},
      {"01110", "10001", "10001", "01110", "10001", "10001", "01110"},
      {"01110", "10001", "10001", "01111", "00001", "00010", "01100"},
  };
  static const char* const kPercent[7] = {"11001", "11010", "00010", "00100", "01000", "01011", "10011"};
  static const char* const kPoint[7] = {"00000", "00000", "00000", "00000", "00000", "01100", "01100"};
  static const char* const kDegree[7] = {"01100", "10010", "10010", "01100", "00000", "00000", "00000"};
  static const char* const kC[7] = {"01110", "10001", "10000", "10000", "10000", "10001", "01110"};
  static const char* const kF[7] = {"11111", "10000", "10000", "11110", "10000", "10000", "10000"};
  static const char* const kDash[7] = {"00000", "00000", "00000", "11111", "00000", "00000", "00000"};
  if (c >= '0' && c <= '9') return kDigits[c - '0'];
  switch (c) {
    case '%': return kPercent;
    case '.': return kPoint;
    case '^': return kDegree;
    case 'C': return kC;
    case 'F': return kF;
    case '-': return kDash;
    default: return kBlank;
  }
}

enum class Icon : uint8_t { None, Battery, Drop };

// 5x7, same cell as a glyph (None has no rows). The battery is the one that moves: its four inner
// rows fill from the bottom, `level` of them (0..4).
inline const char* iconRow(const Icon icon, const int row, const int level) {
  static const char* const kBattery[7] = {"01110", "11111", "10001", "10001", "10001", "10001", "11111"};
  static const char* const kDrop[7] = {"00100", "00100", "01110", "11111", "11111", "11111", "01110"};
  static const char* const kFull = "11111";
  switch (icon) {
    case Icon::None: return nullptr;
    case Icon::Battery: return (row >= 2 && row <= 5 && (5 - row) < level) ? kFull : kBattery[row];
    case Icon::Drop: return kDrop[row];
  }
  return nullptr;
}

inline int batteryLevel(const int percent) { return std::clamp((percent + 12) / 25, 0, 4); }

namespace layout {
// Canvas units. Big digits: 34-unit pitch, 24-unit dots.
inline constexpr int kClockPitch = 34;
inline constexpr int kClockDot = 24;
inline constexpr int kClockLeft = 64;     // centre of the first digit's first dot
inline constexpr int kDigitStride = 216;  // digit-to-digit, centre to centre
inline constexpr int kClockTop = 166;
inline constexpr int kClockRowStride = 7 * kClockPitch + 26;
// Small values: 4.8-unit pitch, 4-unit dots, kept in tenths to stay integer.
inline constexpr int kStatPitchTenths = 48;
inline constexpr int kStatDot = 4;
// Stat columns line up with the digit columns above. Left: the left edge of a
// stat dot (centre - 2) meets the left edge of a clock dot (centre - 12).
// Right: each block is centred under the middle of the second digit column.
inline constexpr int kStatLeft = kClockLeft - kClockDot / 2 + kStatDot / 2;
inline constexpr int kStatRightCentre = kClockLeft + kDigitStride + 2 * kClockPitch;
inline constexpr int kStatRow1 = 44;
inline constexpr int kStatRow2 = 725;
inline constexpr int kGlyphAdvance = 6;   // columns, including the gap
inline constexpr int kValueOffset = 8;    // columns from icon to value
}  // namespace layout

template <class Sink>
void compose(const Model& model, const int screenW, const int screenH, const Sink& sink) {
  // Uniform scale; centre the canvas when the aspect ratio differs.
  const int scaleNum = std::min(screenW * 1000 / kCanvasW, screenH * 1000 / kCanvasH);
  const int offsetX = (screenW - kCanvasW * scaleNum / 1000) / 2;
  const int offsetY = (screenH - kCanvasH * scaleNum / 1000) / 2;
  auto sx = [&](const int tenths) { return offsetX + (tenths * scaleNum + 5000) / 10000; };
  auto sy = [&](const int tenths) { return offsetY + (tenths * scaleNum + 5000) / 10000; };
  auto size = [&](const int units, const int minimum) { return std::max(minimum, (units * scaleNum + 500) / 1000); };

  // --- the clock: two rows of two digits, unlit dots left as ghosts ---
  const int clockDot = size(layout::kClockDot, 4);
  const char* const rows[2] = {model.hh, model.mm};
  for (int row = 0; row < 2; ++row) {
    for (int digit = 0; digit < 2; ++digit) {
      const char* const* g = glyph(rows[row][digit]);
      for (int gy = 0; gy < 7; ++gy) {
        for (int gx = 0; gx < 5; ++gx) {
          const int cx = layout::kClockLeft + digit * layout::kDigitStride + gx * layout::kClockPitch;
          const int cy = layout::kClockTop + row * layout::kClockRowStride + gy * layout::kClockPitch;
          sink.dot(sx(cx * 10), sy(cy * 10), clockDot, g[gy][gx] != '1');
        }
      }
    }
  }

  // --- the 2x2 block: icon, then value, left aligned ---
  const int statDot = size(layout::kStatDot, 2);
  auto value = [&](const int xUnits, const int yUnits, const char* text, const int columnOffset) {
    for (int i = 0; text[i]; ++i) {
      const char* const* g = glyph(text[i]);
      for (int gy = 0; gy < 7; ++gy) {
        for (int gx = 0; gx < 5; ++gx) {
          if (g[gy][gx] != '1') continue;
          const int cx10 = xUnits * 10 + (columnOffset + i * layout::kGlyphAdvance + gx) * layout::kStatPitchTenths;
          const int cy10 = yUnits * 10 + gy * layout::kStatPitchTenths;
          sink.dot(sx(cx10), sy(cy10), statDot, false);
        }
      }
    }
  };
  // `centre` places the block's middle at xUnits instead of its left edge.
  auto stat = [&](const int xUnitsIn, const int yUnits, const Icon icon, const char* text, const bool centre = false) {
    int xUnits = xUnitsIn;
    if (centre) {
      const int columns = (icon == Icon::None ? 0 : layout::kValueOffset) +
                          static_cast<int>(std::strlen(text) - 1) * layout::kGlyphAdvance + 4;
      xUnits = (xUnitsIn * 10 - columns * layout::kStatPitchTenths / 2) / 10;
    }
    if (icon == Icon::None) return value(xUnits, yUnits, text, 0);
    const int level = batteryLevel(model.battery);
    for (int gy = 0; gy < 7; ++gy) {
      const char* const row = iconRow(icon, gy, level);
      for (int gx = 0; gx < 5; ++gx) {
        if (row[gx] != '1') continue;
        sink.dot(sx(xUnits * 10 + gx * layout::kStatPitchTenths), sy(yUnits * 10 + gy * layout::kStatPitchTenths),
                 statDot, false);
      }
    }
    value(xUnits, yUnits, text, layout::kValueOffset);
  };

  if (model.date[0]) stat(layout::kStatLeft, layout::kStatRow1, Icon::None, model.date);
  if (model.battery >= 0) {
    char text[6];
    std::snprintf(text, sizeof(text), "%d%%", std::min(model.battery, 100));
    stat(layout::kStatRightCentre, layout::kStatRow1, Icon::Battery, text, true);
  }
  if (model.climate) {
    stat(layout::kStatLeft, layout::kStatRow2, Icon::None, model.temp);
    stat(layout::kStatRightCentre, layout::kStatRow2, Icon::Drop, model.humidity, true);
  }
}

}  // namespace dotclock
