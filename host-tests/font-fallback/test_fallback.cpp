#include <FontFallback.h>

#include <cassert>
#include <cstdio>

#include "builtinFonts/ubuntu_12_regular.h"
#include "fonts/toybox_10.h"
#include "fonts/toybox_14.h"
#include "fonts/toybox_20.h"
#include "fonts/toybox_30.h"

int main() {
  const EpdFont pixel(&toybox_30), ubuntu(&ubuntu_12_regular);
  for (const auto* face : {&pixel, &ubuntu}) {
    for (const uint32_t cp : {0x2641u, 0x1F728u}) {
      EpdGlyph fallback;
      const auto* glyph = face->getGlyphMetrics(cp, fallback);
      assert(glyph == &fallback && glyph->width == glyph->height && glyph->advanceX > 0);
      int ink = 0;
      for (int y = 0; y < glyph->height; ++y)
        for (int x = 0; x < glyph->width; ++x) ink += syntheticGlyph::ink(cp, x, y, glyph->width, glyph->height);
      assert(ink > 0 && ink < glyph->width * glyph->height);
    }
  }
  assert(!syntheticGlyph::ink(0x2641, 7, 10, 16, 16));
  assert(syntheticGlyph::ink(0x1F728, 7, 7, 16, 16));
  assert(!syntheticGlyph::ink(0x2641, -1, 0, 16, 16));
  assert(!syntheticGlyph::ink(0x1F728, 0, 0, 0, 0));
  assert(syntheticGlyph::isSupported(syntheticGlyph::BLACK_SQUARE));
  assert(!syntheticGlyph::isSupported('A'));
  // Model the complete character coverage advertised by an optional SD face.
  static constexpr EpdUnicodeInterval unicode[] = {{32, 0xffff, 0}};
  EpdFontData sdData = toybox_30;
  sdData.intervals = unicode;
  sdData.intervalCount = 1;
  const EpdFont sd(&sdData);
  std::map<int, EpdFontFamily> fonts;
  fonts.emplace(1, EpdFontFamily(&pixel));
  fonts.emplace(2, EpdFontFamily(&ubuntu));
  fonts.emplace(3, EpdFontFamily(&sd));
  std::map<int, int> fallbacks{{1, 2}, {2, 3}};
  const auto resolve = [&](const char* text) {
    return fontfallback::resolve(fonts, fallbacks, 1, text, EpdFontFamily::REGULAR);
  };
  assert(resolve(nullptr) == 1 && resolve("") == 1);
  assert(resolve("MISIÓN DIARIA: ESPAÑOL ¡SÍ!") == 1);
  assert(resolve("Français") == 2);
  assert(resolve("Çava") == 2);  // È is in the pixel cut now (Spanish/Vietnamese); Ç is not
  assert(resolve("Привет") == 2);
  // Traverse the Ubuntu edge even when Ubuntu cannot cover this character.
  assert(resolve("中文") == 3);
  assert(resolve("Français 中文") == 3);
  assert(resolve("中文 Français") == 3);
  // Language resources cover translated labels, not every possible book title.
  static constexpr EpdUnicodeInterval catalogUnicode[] = {{32, 0x7e, 0}, {0x65e5, 0x65e5, 95}};
  EpdFontData catalogData = toybox_30;
  catalogData.intervals = catalogUnicode;
  catalogData.intervalCount = 2;
  const EpdFont catalog(&catalogData);
  fonts.emplace(4, EpdFontFamily(&catalog));
  const std::map<int, int> catalogFallbacks{{2, 4}};
  for (const auto* text : {"慶.epub", "한글.epub", "红楼梦", "日 慶"}) {
    assert(fontfallback::resolve(fonts, fallbacks, 1, text, EpdFontFamily::REGULAR, &catalogFallbacks) == 3);
    assert(fontfallback::resolve(fonts, fallbacks, 2, text, EpdFontFamily::REGULAR, &catalogFallbacks) == 3);
  }
  assert(fontfallback::resolve(fonts, fallbacks, 1, "日", EpdFontFamily::REGULAR, &catalogFallbacks) == 4);
  assert(fontfallback::resolve(fonts, fallbacks, 2, "English", EpdFontFamily::REGULAR, &catalogFallbacks) == 2);
  // A narrower language face must not lose characters that the UI already has.
  assert(fontfallback::resolve(fonts, fallbacks, 1, "Français 日", EpdFontFamily::REGULAR, &catalogFallbacks) == 3);
  std::map<int, int> languageFallbacks{{2, 3}};
  fallbacks[2] = 1;
  assert(fontfallback::resolve(fonts, fallbacks, 1, "日本語", EpdFontFamily::REGULAR, &languageFallbacks) == 3);
  assert(fontfallback::resolve(fonts, fallbacks, 1, "English", EpdFontFamily::REGULAR, &languageFallbacks) == 1);
  fallbacks.clear();
  assert(resolve("Français") == 1);
  fallbacks.emplace(1, 2);
  assert(resolve("Français") == 2);
  fallbacks.emplace(2, 1);
  assert(resolve("中文") == 1);
  assert(resolve("Français") == 2);
  fonts.erase(2);
  assert(resolve("Français") == 1);

  // The pixel cuts must draw all Vietnamese and the punctuation the interface
  // uses without handing the line to another face: a redirected line loses the
  // pixel weight and, on the 10 and 14 cuts, changes size next to its neighbours.
  const EpdFontData* const cuts[] = {&toybox_10, &toybox_14, &toybox_20, &toybox_30};
  const char* const covered =
      "aàảãáạăằẳẵắặâầẩẫấậeèẻẽéẹêềểễếệiìỉĩíịoòỏõóọôồổỗốộơờởỡớợuùủũúụưừửữứựyỳỷỹýỵđ"
      "AÀẢÃÁẠĂẰẲẴẮẶÂẦẨẪẤẬEÈẺẼÉẸÊỀỂỄẾỆIÌỈĨÍỊOÒỎÕÓỌÔỒỔỖỐỘƠỜỞỠỚỢUÙỦŨÚỤƯỪỬỮỨỰYỲỶỸÝỴĐ"
      "·…“”‘’–—°×«»•−→←¡¿ÑñÜü";
  for (const EpdFontData* cut : cuts) {
    const EpdFont face(cut);
    const char* cursor = covered;
    uint32_t cp;
    while ((cp = utf8NextCodepoint(reinterpret_cast<const uint8_t**>(&cursor)))) {
      if (!face.hasCodepoint(cp)) std::printf("toybox cut %d lacks U+%04X\n", cut->advanceY, cp);
      assert(face.hasCodepoint(cp));
    }
    // The dot below must be as wide as the cut's stem ("I"), not a stray pixel.
    EpdFontFamily family(&face);
    const EpdGlyph* stem = family.getGlyph('I');
    for (const uint32_t mark : {0x1EA1u, 0x1ECBu, 0x1EE3u, 0x1EADu}) {
      const EpdGlyph* glyph = family.getGlyph(mark);
      assert(stem && glyph && glyph->height > glyph->top);
      const int w = glyph->width, lastRow = glyph->height - 1;
      int ink = 0;
      for (int x = 0; x < w; ++x) {
        const int bit = lastRow * w + x;
        ink += (cut->bitmap[glyph->dataOffset + bit / 8] >> (7 - bit % 8)) & 1;
      }
      assert(ink >= stem->width - 1);
    }
    // Arrows are the cut's own, not a fixed bitmap: they scale with the cut.
    const EpdGlyph* arrow = family.getGlyph(0x2192);
    assert(arrow && arrow->height >= family.getGlyph('<')->height);
  }
  {
    const EpdFont tight(&toybox_14), ubuntu12(&ubuntu_12_regular);
    std::map<int, EpdFontFamily> ui;
    ui.emplace(1, EpdFontFamily(&tight));
    ui.emplace(2, EpdFontFamily(&ubuntu12));
    const std::map<int, int> toUbuntu{{1, 2}};
    const auto where = [&](const char* text) {
      return fontfallback::resolve(ui, toUbuntu, 1, text, EpdFontFamily::REGULAR);
    };
    // The audit's failing lines: they stay on the pixel face.
    assert(where("2. Đơn vị nhiệt độ °C / °F") == 1);
    assert(where("Từ bản beta v2.1.7–v2.1.9: Home Dạng trượt gọn hơn") == 1);
    assert(where("Cài đặt → Hiển thị → Màn hình ngủ → Đồng hồ chấm") == 1);
    assert(where("Đã ăn: 3 → 4 · -1 thức ăn … “xong”") == 1);
    // Fewer undrawn characters wins: the Ubuntu face has no arrow, but two cedillas
    // outweigh one arrow, so the line goes to Ubuntu instead of dropping both.
    assert(where("Français, garçon → Español") == 2);
    // One against one is a tie, and a tie keeps the pixel face.
    assert(where("Français → Español") == 1);
  }
  std::puts("Real pixel/Ubuntu coverage, Spanish identity, SD chaining, map reset and cycles passed.");
}
