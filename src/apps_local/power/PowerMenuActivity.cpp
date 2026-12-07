#include "PowerMenuActivity.h"

#include <BoardConfig.h>
#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <I18n.h>
#include <Memory.h>

#include <algorithm>
#include <cstring>

#include "HapticFeedback.h"
#include "MappedInputManager.h"
#include "../profiles/PinEntryActivity.h"
#include "../profiles/ProfileManageActivity.h"
#include "../profiles/ProfileManager.h"
#include "../ui/PixelMenuTheme.h"
#include "PowerMenuScreen.h"

namespace fui = freeink::ui;

namespace powermenu {
namespace {
Action pending = Action::None;
}
void request(Action action) { pending = action; }
Action take() {
  const auto result = pending;
  pending = Action::None;
  return result;
}
}  // namespace powermenu

PowerMenuActivity::PowerMenuActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("PowerMenu", renderer, mappedInput), UiAppHost(renderer) {}

void PowerMenuActivity::onEnter() {
  Activity::onEnter();
  chosen = powermenu::Action::None;
  firstPaintDone = false;
  reloadProfiles();
  buttonFocus = !mappedInput.hasTouch();
  focusIndex = static_cast<int>(profiles_.size()) + 1;  // Default to Sleep on button-driven navigation
  resetUi();
  app.on(powermenu::ActionProfile, &PowerMenuActivity::profileActionTrampoline, this);
  app.on(powermenu::ActionManage, &PowerMenuActivity::manageActionTrampoline, this);
  app.on(powermenu::ActionPower, &PowerMenuActivity::powerActionTrampoline, this);
  app.setScreen(&PowerMenuActivity::screenTrampoline, this);
  requestUpdate();
}

void PowerMenuActivity::onExit() {
  powermenu::request(chosen);
  Activity::onExit();
}

void PowerMenuActivity::reloadProfiles() {
  const auto& mgr = profiles::Manager::getInstance();
  profiles_ = mgr.registry().profiles;
  const char* activeId = mgr.activeProfile().id;
  profileTiles_.clear();
  profileTiles_.reserve(profiles_.size());
  for (const auto& entry : profiles_) {
    profileui::TileInfo tile;
    tile.name = profiles::displayName(entry);
    tile.active = std::strcmp(entry.id, activeId) == 0;
    tile.locked = entry.hasPin();
    profileTiles_.push_back(tile);
  }
  const int total = totalFocusItems();
  if (total > 0 && focusIndex >= total) focusIndex = total - 1;
}

int PowerMenuActivity::totalFocusItems() const {
  return static_cast<int>(profiles_.size()) + 1 + 3;  // profiles + Manage + Sleep/Off/Restart
}

void PowerMenuActivity::screenTrampoline(UiScreen& screen, void* user) {
  static_cast<PowerMenuActivity*>(user)->buildScreen(screen);
}

void PowerMenuActivity::profileActionTrampoline(const fui::ActionEvent& event, void* user) {
  auto* self = static_cast<PowerMenuActivity*>(user);
  self->buttonFocus = false;
  haptic_feedback::touchAction(false);
  self->app.clearTapFlash();
  self->activateProfileIndex(event.value);
}

void PowerMenuActivity::manageActionTrampoline(const fui::ActionEvent&, void* user) {
  auto* self = static_cast<PowerMenuActivity*>(user);
  self->buttonFocus = false;
  haptic_feedback::touchAction(false);
  self->app.clearTapFlash();
  self->openManageProfiles();
}

void PowerMenuActivity::powerActionTrampoline(const fui::ActionEvent& event, void* user) {
  auto* self = static_cast<PowerMenuActivity*>(user);
  if (event.value < 1 || event.value > 3) return;
  self->buttonFocus = false;
  haptic_feedback::touchAction(false);
  self->app.clearTapFlash();
  self->chosen = static_cast<powermenu::Action>(event.value);
  self->finish();
}

void PowerMenuActivity::moveFocus(const int delta) {
  const int total = totalFocusItems();
  if (total <= 0) return;
  focusIndex = (focusIndex + delta + total) % total;
  buttonFocus = true;
  app.clearTapFlash();
  requestUpdate();
}

void PowerMenuActivity::activateFocus(const int index) {
  const int profileCount = static_cast<int>(profiles_.size());
  if (index >= 0 && index < profileCount) {
    activateProfileIndex(index);
    return;
  }
  if (index == profileCount) {
    openManageProfiles();
    return;
  }
  const int powerIdx = index - (profileCount + 1);
  if (powerIdx >= 0 && powerIdx < 3) {
    chosen = static_cast<powermenu::Action>(powerIdx + 1);
    finish();
  }
}

void PowerMenuActivity::activateProfileIndex(const int index) {
  if (index < 0 || index >= static_cast<int>(profiles_.size())) return;
  const auto& target = profiles_[static_cast<size_t>(index)];
  auto& mgr = profiles::Manager::getInstance();
  if (std::strcmp(target.id, mgr.activeProfile().id) == 0) {
    chosen = powermenu::Action::None;
    finish();
    return;
  }
  if (target.hasPin()) {
    const std::string targetId = target.id;
    auto pinAct = makeUniqueNoThrow<PinEntryActivity>(renderer, mappedInput, PinEntryActivity::Mode::Verify,
                                                      profiles::displayName(target), targetId);
    if (!pinAct) return;
    startActivityForResult(std::move(pinAct), [this, targetId](const ActivityResult& res) {
      if (!res.isCancelled) {
        profiles::Manager::getInstance().switchToProfile(targetId.c_str());
        return;
      }
      reloadProfiles();
      resetUi();
      requestUpdate();
    });
    return;
  }
  mgr.switchToProfile(target.id);
}

void PowerMenuActivity::openManageProfiles() {
  auto manage = makeUniqueNoThrow<ProfileManageActivity>(renderer, mappedInput);
  if (!manage) return;
  startActivityForResult(std::move(manage), [this](const ActivityResult&) {
    reloadProfiles();
    resetUi();
    requestUpdate();
  });
}

void PowerMenuActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    chosen = powermenu::Action::None;
    finish();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    buttonFocus = true;
    activateFocus(focusIndex);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Left)) {
    moveFocus(-1);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Right)) {
    moveFocus(1);
    return;
  }

  buttonNavigator.onNextPress([this] { moveFocus(1); });
  buttonNavigator.onPreviousPress([this] { moveFocus(-1); });

  const auto route = UiAppHost::routeTouch(mappedInput);
  if (route.routed && route.snap.touchReleased && buttonFocus) {
    buttonFocus = false;
    requestUpdate();
  }
  if (route.routed && app.invalidated()) requestUpdate();
}

void PowerMenuActivity::buildScreen(UiScreen& screen) {
  pixelui::FontScope fonts(uiTarget, renderer, I18N.getLanguage() != Language::EN);
  powermenu::build(screen, profileTiles_.data(), static_cast<int>(profileTiles_.size()), focusIndex, buttonFocus);
}

void PowerMenuActivity::render(RenderLock&&) {
  renderer.clearScreen();
  pixelui::drawHeader(renderer, tr(STR_POWER_MENU), I18N.getLanguage() != Language::EN);
  renderUi();
  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  const bool clean = !firstPaintDone && BoardConfig::isSticky();
  renderer.displayBuffer(clean ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
  firstPaintDone = true;
}
