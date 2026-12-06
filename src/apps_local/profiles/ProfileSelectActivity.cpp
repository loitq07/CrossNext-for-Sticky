#include "ProfileSelectActivity.h"

#include <BoardConfig.h>
#include <HalClock.h>
#include <I18n.h>
#include <Memory.h>

#include <cstdio>
#include <cstring>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "PinEntryActivity.h"
#include "ProfileManageActivity.h"
#include "ProfileManager.h"
#include "apps_local/ui/PixelMenuTheme.h"
#include "apps_local/ui/SettingsRowIcon.h"
#include "components/HeaderBackTapTarget.h"

namespace fui = freeink::ui;

ProfileSelectActivity::ProfileSelectActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, Mode mode,
                                             std::function<void()> onUnlockedSameProfile)
    : UiListActivity("ProfileSelect", renderer, mappedInput, false, true),
      mode_(mode),
      onUnlockedSameProfile_(std::move(onUnlockedSameProfile)),
      showManageRow_(mode == Mode::Switch) {
  if (mode_ != Mode::Switch) {
    setEdgeBackEnabled(false, true);
  }
}

void ProfileSelectActivity::onEnter() {
  const auto& mgr = profiles::Manager::getInstance();
  rebuildRows();
  autoPromptPending_ =
      ((mode_ == Mode::WakeGate) || (mode_ == Mode::BootGate && profiles_.size() == 1)) && mgr.activeProfile().hasPin();

  UiListActivity::onEnter();

  const char* activeId = mgr.activeProfile().id;
  for (size_t i = 0; i < profiles_.size(); ++i) {
    if (std::strcmp(profiles_[i].id, activeId) == 0) {
      activeNav().selected = static_cast<int>(i);
      break;
    }
  }
}

void ProfileSelectActivity::render(RenderLock&& lock) {
  if (autoPromptPending_) return;
  UiListActivity::render(std::move(lock));
}

void ProfileSelectActivity::loop() {
  if (autoPromptPending_) {
    autoPromptPending_ = false;
    promptPinForProfile(profiles::Manager::getInstance().activeProfile());
    return;
  }
  UiListActivity::loop();
}

int ProfileSelectActivity::listCount() const {
  return static_cast<int>(profiles_.size()) + (showManageRow_ ? 1 : 0);
}

const char* ProfileSelectActivity::headerTitle() const {
  return mode_ == Mode::Switch ? tr(STR_PROFILE_SWITCH) : tr(STR_PROFILE_SELECT);
}

void ProfileSelectActivity::drawChrome() {
  auto target = toybox::makeTarget(renderer);
  pixelui::bindFonts(target, renderer, I18N.getLanguage() != Language::EN);
  pixelui::Header model;
  model.title = headerTitle();
  model.back = (mode_ == Mode::Switch) && BoardConfig::hasTouch();
  static fui::HeaderProps status;
  status.status.battery.label = nullptr;
  GUI.applyHeaderStatus(renderer, status);
  static char clock[10];
  clock[0] = 0;
  if (SETTINGS.clockShowInHeader && halClock.formatTime(clock, sizeof(clock), SETTINGS.clockFormat == 1))
    model.clockText = clock;
  model.battery = status.status.battery.percent;
  model.charging = status.status.battery.charging;
  model.showPercent = status.status.battery.label != nullptr;
  model.wifi = status.status.showWifi;
  model.bluetooth = status.status.showBluetooth;
  pixelui::header(target, target.deviceContext(), model);
  if (model.back) {
    const auto back = pixelui::geometry(target.deviceContext()).back;
    HeaderBackTapTarget::set(back.x, back.y, back.width, back.height);
  } else {
    HeaderBackTapTarget::clear();
  }
}

void ProfileSelectActivity::drawFooter() {
  const char* backLabel = (mode_ == Mode::Switch) ? tr(STR_BACK) : "";
  const auto labels = mappedInput.mapLabels(backLabel, tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
}

void ProfileSelectActivity::onBackButton() {
  if (mode_ == Mode::Switch) {
    finish();
  }
}

void ProfileSelectActivity::rebuildRows() {
  const auto& mgr = profiles::Manager::getInstance();
  profiles_ = mgr.registry().profiles;
  const char* activeId = mgr.activeProfile().id;

  rowValues_.clear();
  rowItems_.clear();
  const int total = listCount();
  rowValues_.resize(static_cast<size_t>(total));
  rowItems_.resize(static_cast<size_t>(total));

  for (size_t i = 0; i < profiles_.size(); ++i) {
    const auto& p = profiles_[i];
    const bool isActive = std::strcmp(p.id, activeId) == 0;
    if (isActive && p.hasPin()) {
      rowValues_[i] = std::string(tr(STR_PROFILE_ACTIVE)) + " · " + tr(STR_PROFILE_LOCKED);
    } else if (isActive) {
      rowValues_[i] = tr(STR_PROFILE_ACTIVE);
    } else if (p.hasPin()) {
      rowValues_[i] = tr(STR_PROFILE_LOCKED);
    }
    rowItems_[i].label = profiles::displayName(p);
    rowItems_[i].value = rowValues_[i].empty() ? nullptr : rowValues_[i].c_str();
    rowItems_[i].icon = p.hasPin() ? settingsicons::Lock : settingsicons::Home;
    rowItems_[i].actionValue = static_cast<int16_t>(i);
  }

  if (showManageRow_) {
    const size_t idx = profiles_.size();
    rowItems_[idx].label = tr(STR_PROFILE_MANAGE);
    rowItems_[idx].icon = settingsicons::Sliders;
    rowItems_[idx].actionValue = static_cast<int16_t>(idx);
  }
}

void ProfileSelectActivity::buildScreen(UiScreen& screen) {
  pixelui::FontScope fonts(uiTarget, renderer, I18N.getLanguage() != Language::EN);
  pixelui::begin(screen, pixelui::kPageReserve);

  fui::ListProps props;
  props.items = rowItems_.data();
  props.count = static_cast<uint16_t>(rowItems_.size());
  props.action = ACTION_ROW;
  syncListViewport(screen, props);
  rows_.bind(props, screen.target(), screen.body());
  pixelui::list(screen, props, false, false, pixelui::kBorder, false, false);
}

void ProfileSelectActivity::activateIndex(const int index) {
  if (index < 0 || index >= listCount()) return;
  app.clearTapFlash();

  if (showManageRow_ && index == static_cast<int>(profiles_.size())) {
    auto manage = makeUniqueNoThrow<ProfileManageActivity>(renderer, mappedInput);
    if (!manage) return;
    startActivityForResult(std::move(manage), [this](const ActivityResult&) {
      rebuildRows();
      resetUi();
      requestUpdate();
    });
    return;
  }

  const auto& target = profiles_[static_cast<size_t>(index)];
  if (mode_ == Mode::Switch && std::strcmp(target.id, profiles::Manager::getInstance().activeProfile().id) == 0) {
    finish();
    return;
  }

  if (target.hasPin()) {
    promptPinForProfile(target);
    return;
  }

  completeUnlockFor(target.id);
}

void ProfileSelectActivity::promptPinForProfile(const profiles::ProfileEntry& entry) {
  const std::string targetId = entry.id;
  auto pinActivity = makeUniqueNoThrow<PinEntryActivity>(renderer, mappedInput, PinEntryActivity::Mode::Verify,
                                                       profiles::displayName(entry), targetId);
  if (!pinActivity) return;
  startActivityForResult(std::move(pinActivity), [this, targetId](const ActivityResult& res) {
    if (!res.isCancelled) {
      completeUnlockFor(targetId);
    } else {
      requestUpdate();
    }
  });
}

void ProfileSelectActivity::completeUnlockFor(const std::string& profileId) {
  auto& mgr = profiles::Manager::getInstance();
  if (std::strcmp(profileId.c_str(), mgr.activeProfile().id) == 0) {
    if (mode_ == Mode::Switch) {
      finish();
    } else if (onUnlockedSameProfile_) {
      onUnlockedSameProfile_();
    } else {
      onGoHome();
    }
    return;
  }
  mgr.switchToProfile(profileId.c_str());
}
