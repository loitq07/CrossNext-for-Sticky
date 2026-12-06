#include "PinEntryActivity.h"

#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>

#include "HapticFeedback.h"
#include "MappedInputManager.h"
#include "ProfileCore.h"
#include "ProfileManager.h"
#include "apps_local/ui/LightUi.h"
#include "apps_local/ui/PixelMenu.h"
#include "apps_local/ui/PixelMenuTheme.h"

namespace fui = freeink::ui;

namespace {

int cellKeyValue(int cell) {
  if (cell >= 0 && cell <= 8) return cell + 1;
  if (cell == 9) return 10;   // Clear
  if (cell == 10) return 0;   // '0'
  return 11;                  // Del
}

const char* cellLabel(int cell) {
  static constexpr const char* kLabels[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", nullptr, "0", nullptr};
  if (cell == 9) return tr(STR_PIN_CLEAR);
  if (cell == 11) return tr(STR_PIN_DEL);
  return kLabels[cell];
}

}  // namespace

PinEntryActivity::PinEntryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, Mode mode,
                                   std::string profileName, std::string targetProfileId)
    : Activity("PinEntry", renderer, mappedInput),
      UiAppHost(renderer),
      mode_(mode),
      profileName_(std::move(profileName)),
      targetProfileId_(std::move(targetProfileId)) {}

void PinEntryActivity::onEnter() {
  Activity::onEnter();
  buttonFocus_ = !mappedInput.hasTouch();
  entered_.clear();
  firstPin_.clear();
  errorMsg_.clear();
  step_ = 0;
  resetUi();
  app.on(ACTION_KEY, &PinEntryActivity::keyActionTrampoline, this);
  app.setScreen(&PinEntryActivity::screenTrampoline, this);
  requestUpdate();
}

void PinEntryActivity::screenTrampoline(UiScreen& screen, void* user) {
  static_cast<PinEntryActivity*>(user)->buildScreen(screen);
}

void PinEntryActivity::keyActionTrampoline(const fui::ActionEvent& event, void* user) {
  auto* self = static_cast<PinEntryActivity*>(user);
  self->buttonFocus_ = false;
  haptic_feedback::touchAction(false);
  self->handleKey(event.value);
}

bool PinEntryActivity::inCooldown() const {
  return cooldownUntilMs_ != 0 && static_cast<long>(cooldownUntilMs_ - millis()) > 0;
}

int PinEntryActivity::cooldownSecondsLeft() const {
  if (!inCooldown()) return 0;
  const long remaining = static_cast<long>(cooldownUntilMs_ - millis());
  return static_cast<int>((remaining + 999) / 1000);
}

std::optional<uint32_t> PinEntryActivity::nextLoopWakeDelayMs(uint32_t) const {
  if (inCooldown()) return 250;
  return std::nullopt;
}

void PinEntryActivity::cancelEntry() {
  ActivityResult res;
  res.isCancelled = true;
  setResult(std::move(res));
  finish();
}

void PinEntryActivity::handleKey(const int value) {
  if (inCooldown()) {
    requestUpdate();
    return;
  }

  if (value == kKeyClear) {
    if (!entered_.empty() || !errorMsg_.empty()) {
      entered_.clear();
      errorMsg_.clear();
      requestUpdate();
    }
    return;
  }

  if (value == kKeyDel) {
    if (!entered_.empty()) {
      entered_.pop_back();
      errorMsg_.clear();
      requestUpdate();
    }
    return;
  }

  if (value >= 0 && value <= 9) {
    if (entered_.size() < profiles::kPinLength) {
      errorMsg_.clear();
      entered_.push_back(static_cast<char>('0' + value));
      if (entered_.size() == profiles::kPinLength) {
        submitCompletePin();
      } else {
        requestUpdate();
      }
    }
  }
}

void PinEntryActivity::submitCompletePin() {
  if (mode_ == Mode::Create) {
    if (step_ == 0) {
      firstPin_ = entered_;
      entered_.clear();
      step_ = 1;
      errorMsg_.clear();
      requestUpdate();
      return;
    }
    if (entered_ == firstPin_) {
      KeyboardResult res;
      res.text = entered_;
      setResult(ActivityResult(std::move(res)));
      finish();
      return;
    }
    firstPin_.clear();
    entered_.clear();
    step_ = 0;
    errorMsg_ = tr(STR_PIN_MISMATCH);
    requestUpdate();
    return;
  }

  const profiles::ProfileEntry* target = profiles::Manager::getInstance().findProfile(targetProfileId_.c_str());
  if (!target || profiles::verifyPin(*target, entered_.c_str())) {
    KeyboardResult res;
    res.text = entered_;
    setResult(ActivityResult(std::move(res)));
    finish();
    return;
  }

  failedAttempts_++;
  entered_.clear();
  if (failedAttempts_ >= profiles::kMaxPinAttempts) {
    cooldownUntilMs_ = millis() + profiles::kPinCooldownMs;
    lastCooldownSec_ = cooldownSecondsLeft();
    char buf[64];
    std::snprintf(buf, sizeof(buf), tr(STR_PIN_WAIT_FORMAT), lastCooldownSec_);
    errorMsg_ = buf;
  } else {
    errorMsg_ = tr(STR_PIN_INCORRECT);
  }
  requestUpdate();
}

void PinEntryActivity::loop() {
  if (inCooldown()) {
    const int sec = cooldownSecondsLeft();
    if (sec != lastCooldownSec_) {
      lastCooldownSec_ = sec;
      char buf[64];
      std::snprintf(buf, sizeof(buf), tr(STR_PIN_WAIT_FORMAT), sec);
      errorMsg_ = buf;
      requestUpdate();
    }
  } else if (cooldownUntilMs_ != 0) {
    cooldownUntilMs_ = 0;
    lastCooldownSec_ = -1;
    failedAttempts_ = 0;
    errorMsg_.clear();
    requestUpdate();
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    cancelEntry();
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    buttonFocus_ = true;
    handleKey(cellKeyValue(focusIndex_));
    return;
  }

  int col = focusIndex_ % 3;
  int row = focusIndex_ / 3;
  bool moved = false;
  if (mappedInput.wasReleased(MappedInputManager::Button::Left)) {
    col = (col + 2) % 3;
    moved = true;
  } else if (mappedInput.wasReleased(MappedInputManager::Button::Right)) {
    col = (col + 1) % 3;
    moved = true;
  } else if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    row = (row + 3) % 4;
    moved = true;
  } else if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    row = (row + 1) % 4;
    moved = true;
  }
  if (moved) {
    focusIndex_ = row * 3 + col;
    buttonFocus_ = true;
    requestUpdate();
    return;
  }

  const auto route = UiAppHost::routeTouch(mappedInput);
  if (route.routed && app.invalidated()) requestUpdate();
}

void PinEntryActivity::buildScreen(UiScreen& screen) {
  pixelui::FontScope fonts(uiTarget, renderer, I18N.getLanguage() != Language::EN);
  const auto body = pixelui::geometry(screen.device(), pixelui::kPageReserve).body;
  const bool wide = body.width > body.height;

  // Profile name subtitle at top of body
  const int subH = 30;
  pixelui::text(screen.target(), fui::makeRect(body.x, body.y, body.width, subH), profileName_.c_str(), pixelui::kBody,
                fui::Color::Black, fui::TextAlign::Center, false, pixelui::LabelCase::Preserve);

  // 4 PIN dot boxes
  const int boxSize = wide ? 44 : 52;
  const int boxGap = wide ? 14 : 18;
  const int dotsW = 4 * boxSize + 3 * boxGap;
  const int dotsX = body.x + (body.width - dotsW) / 2;
  const int dotsY = body.y + subH + (wide ? 6 : 14);
  for (size_t i = 0; i < profiles::kPinLength; ++i) {
    const auto box = fui::makeRect(dotsX + static_cast<int>(i) * (boxSize + boxGap), dotsY, boxSize, boxSize);
    lightui::surface(screen.target(), box, lightui::paper);
    lightui::outline(screen.target(), box, lightui::ink, pixelui::kBorder);
    if (i < entered_.size()) {
      const int dot = boxSize / 3;
      screen.target().fill(fui::makeRect(box.x + (boxSize - dot) / 2, box.y + (boxSize - dot) / 2, dot, dot),
                           lightui::ink, dot / 2);
    }
  }

  // Error or hint message below dots
  const int errY = dotsY + boxSize + (wide ? 4 : 8);
  const int errH = 26;
  if (!errorMsg_.empty()) {
    pixelui::text(screen.target(), fui::makeRect(body.x, errY, body.width, errH), errorMsg_.c_str(), pixelui::kSmall,
                  fui::Color::Black, fui::TextAlign::Center, true, pixelui::LabelCase::Preserve);
  }

  // 3x4 keypad grid
  const int gridTop = errY + errH + (wide ? 6 : 12);
  const int gridAvailH = std::max(160, body.bottom() - gridTop);
  const int keyGap = wide ? 10 : 14;
  const int keyW = std::min(wide ? 170 : 128, (body.width - 2 * keyGap) / 3);
  const int keyH = std::min(wide ? 56 : 84, (gridAvailH - 3 * keyGap) / 4);
  const int gridW = 3 * keyW + 2 * keyGap;
  const int gridX = body.x + (body.width - gridW) / 2;

  for (int cell = 0; cell < 12; ++cell) {
    const int col = cell % 3;
    const int row = cell / 3;
    const auto rect = fui::makeRect(gridX + col * (keyW + keyGap), gridTop + row * (keyH + keyGap), keyW, keyH);
    const int val = cellKeyValue(cell);
    const bool selected = buttonFocus_ && focusIndex_ == cell;
    const bool isAction = (cell == 9 || cell == 11);

    lightui::surface(screen.target(), rect, selected ? lightui::selected : lightui::paper);
    lightui::outline(screen.target(), rect, lightui::ink, selected ? 3 : pixelui::kBorder);
    const auto fg = selected ? fui::Color::White : fui::Color::Black;
    const fui::FontId font = isAction ? pixelui::kSmall : pixelui::kTitle;
    pixelui::text(screen.target(), rect, cellLabel(cell), font, fg, fui::TextAlign::Center, !isAction,
                  pixelui::LabelCase::Preserve);
    screen.frame().hit(rect, ACTION_KEY, static_cast<int16_t>(val), fui::InputTouch);
  }
}

void PinEntryActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const char* title = mode_ == Mode::Verify ? tr(STR_PIN_ENTER)
                      : step_ == 0          ? tr(STR_PIN_ENTER_NEW)
                                            : tr(STR_PIN_CONFIRM);
  pixelui::drawHeader(renderer, title, I18N.getLanguage() != Language::EN);
  renderUi();
  const auto labels = mappedInput.mapLabels(tr(STR_CANCEL), tr(STR_SELECT), "", "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
