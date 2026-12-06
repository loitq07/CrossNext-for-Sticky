// Ported from Sticky Stream Deck (MIT License)
#include "StreamDeckActivity.h"

#include <Arduino.h>
#include <I18n.h>

#include <cstdio>

#include "../../HapticFeedback.h"
#include "../../MappedInputManager.h"
#include "../Shelf.h"
#include "../ui/PixelMenuTheme.h"
#include "../ui/ToyboxFonts.h"

namespace {

constexpr int kW = 800;
constexpr int kH = 480;
constexpr int kCols = 5;
constexpr int kRows = 3;
constexpr int kPadX = 16;
constexpr int kTopY = 64;
constexpr int kGap = 12;
constexpr int kCellW = (kW - 2 * kPadX - (kCols - 1) * kGap) / kCols;
constexpr int kCellH = (kH - kTopY - 16 - (kRows - 1) * kGap) / kRows;

struct DeckKey {
  const char* label;
  const char* shortCode;
  const char* serialCmd;
  bool useI18n;
  StrId labelId;
};

constexpr DeckKey kKeys[15] = {
    {"Discord", "DSC", "DECK:0:Discord", false, StrId::STR_DECK_PREV},
    {"WhatsApp", "WA", "DECK:1:WhatsApp", false, StrId::STR_DECK_PREV},
    {"CAD", "CAD", "DECK:2:Autodesk", false, StrId::STR_DECK_PREV},
    {"Chrome", "CHR", "DECK:3:Chrome", false, StrId::STR_DECK_PREV},
    {"Brave", "BRV", "DECK:4:Brave", false, StrId::STR_DECK_PREV},
    {"Inkscape", "INK", "DECK:5:Inkscape", false, StrId::STR_DECK_PREV},
    {"VS Code", "VSC", "DECK:6:VSCode", false, StrId::STR_DECK_PREV},
    {"DaVinci", "DVR", "DECK:7:DaVinci", false, StrId::STR_DECK_PREV},
    {"KiCad", "KIC", "DECK:8:KiCad", false, StrId::STR_DECK_PREV},
    {"WeChat", "WCH", "DECK:9:WeChat", false, StrId::STR_DECK_PREV},
    {"Prev Track", "<<", "DECK:10:PrevTrack", true, StrId::STR_DECK_PREV},
    {"Play/Pause", ">||", "DECK:11:PlayPause", true, StrId::STR_DECK_PLAY},
    {"Next Track", ">>", "DECK:12:NextTrack", true, StrId::STR_DECK_NEXT},
    {"Vol Down", "VOL-", "DECK:13:VolDown", true, StrId::STR_DECK_VOLDN},
    {"Vol Up", "VOL+", "DECK:14:VolUp", true, StrId::STR_DECK_VOLUP},
};

bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

}  // namespace

StreamDeckActivity::StreamDeckActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("StreamDeck", renderer, mappedInput) {}

StreamDeckActivity::~StreamDeckActivity() = default;

std::unique_ptr<Activity> StreamDeckActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return std::unique_ptr<Activity>(new (std::nothrow) StreamDeckActivity(renderer, mappedInput));
}

void StreamDeckActivity::onEnter() {
  Activity::onEnter();
  savedOrientation_ = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::LandscapeClockwise);
  toybox::ensureFonts(renderer);
  lastPressed_ = -1;
  fullRefresh_ = true;
  requestUpdate();
}

void StreamDeckActivity::onExit() {
  renderer.setOrientation(savedOrientation_);
  Activity::onExit();
}

void StreamDeckActivity::loop() {
  if (lastPressed_ >= 0 && static_cast<int32_t>(millis() - flashUntilMs_) >= 0) {
    lastPressed_ = -1;
    requestUpdate();
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    shelf::leave(renderer, mappedInput);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    std::puts("DECK:BTN:UP");
    std::fflush(stdout);
    haptic_feedback::touchAction();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    std::puts("DECK:BTN:DOWN");
    std::fflush(stdout);
    haptic_feedback::touchAction();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    std::puts("DECK:BTN:OK");
    std::fflush(stdout);
    haptic_feedback::touchAction();
    return;
  }

  int tx = 0, ty = 0;
  if (!mappedInput.wasScreenTapped(tx, ty)) return;
  if (inRect(tx, ty, 0, 0, 100, 60)) {
    haptic_feedback::touchAction();
    shelf::leave(renderer, mappedInput);
    return;
  }

  for (int i = 0; i < 15; ++i) {
    const int r = i / kCols;
    const int c = i % kCols;
    const int x = kPadX + c * (kCellW + kGap);
    const int y = kTopY + r * (kCellH + kGap);
    if (inRect(tx, ty, x, y, kCellW, kCellH)) {
      std::puts(kKeys[i].serialCmd);
      std::fflush(stdout);
      lastPressed_ = i;
      flashUntilMs_ = millis() + 450;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
  }
}

void StreamDeckActivity::render(RenderLock&&) {
  renderer.clearScreen();
  pixelui::drawHeader(renderer, tr(STR_DECK_TITLE), false);

  for (int i = 0; i < 15; ++i) {
    const int r = i / kCols;
    const int c = i % kCols;
    const int x = kPadX + c * (kCellW + kGap);
    const int y = kTopY + r * (kCellH + kGap);
    const bool active = (i == lastPressed_);
    if (active) {
      renderer.fillRoundedRect(x, y, kCellW, kCellH, 12, Black);
    } else {
      renderer.drawRoundedRect(x, y, kCellW, kCellH, 2, 12, true);
    }
    const int cw = renderer.getTextWidth(toybox::kDisplayFontId, kKeys[i].shortCode);
    renderer.drawText(toybox::kDisplayFontId, x + (kCellW - cw) / 2, y + 28, kKeys[i].shortCode, !active);
    const char* lbl = kKeys[i].useI18n ? I18N.get(kKeys[i].labelId) : kKeys[i].label;
    const int lw = renderer.getTextWidth(toybox::kButtonFontId, lbl);
    renderer.drawText(toybox::kButtonFontId, x + (kCellW - lw) / 2, y + 84, lbl, !active);
  }

  if (fullRefresh_) {
    fullRefresh_ = false;
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}
