#include "ProfileManageActivity.h"

#include <I18n.h>
#include <Memory.h>

#include <cstring>

#include "MappedInputManager.h"
#include "PinEntryActivity.h"
#include "ProfileManager.h"
#include "activities/util/ConfirmationActivity.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "apps_local/ui/PixelMenuTheme.h"
#include "apps_local/ui/SettingsRowIcon.h"

namespace fui = freeink::ui;

ProfileManageActivity::ProfileManageActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("ProfileManage", renderer, mappedInput, false, true) {}

void ProfileManageActivity::onEnter() {
  rebuildRows();
  UiListActivity::onEnter();
}

int ProfileManageActivity::listCount() const { return static_cast<int>(rowItems_.size()); }

const char* ProfileManageActivity::headerTitle() const { return tr(STR_PROFILES); }

bool ProfileManageActivity::handleCustomInput() {
  return optionPopup_.handleInput(mappedInput, [this] { requestUpdate(); });
}

void ProfileManageActivity::render(RenderLock&& lock) {
  if (optionPopup_.processRender(renderer, mappedInput)) return;
  UiListActivity::render(std::move(lock));
}

void ProfileManageActivity::rebuildRows() {
  const auto& mgr = profiles::Manager::getInstance();
  const auto& reg = mgr.registry();
  profiles_ = reg.profiles;
  const char* activeId = mgr.activeProfile().id;

  const size_t profileCount = profiles_.size();
  const size_t total = profileCount + 3;  // profiles + New Profile + Prompt on boot + Lock on wake
  rowValues_.assign(total, std::string());
  rowItems_.assign(total, fui::ListItem{});

  for (size_t i = 0; i < profileCount; ++i) {
    const auto& p = profiles_[i];
    const bool isActive = std::strcmp(p.id, activeId) == 0;
    if (isActive && p.hasPin()) {
      rowValues_[i] = std::string(tr(STR_PROFILE_ACTIVE)) + " · " + tr(STR_PROFILE_LOCKED);
    } else if (isActive) {
      rowValues_[i] = tr(STR_PROFILE_ACTIVE);
    } else if (p.hasPin()) {
      rowValues_[i] = tr(STR_PROFILE_LOCKED);
    } else {
      rowValues_[i] = tr(STR_PROFILE_NO_PIN);
    }
    rowItems_[i].label = profiles::displayName(p);
    rowItems_[i].value = rowValues_[i].c_str();
    rowItems_[i].icon = p.hasPin() ? settingsicons::Lock : settingsicons::Home;
    rowItems_[i].actionValue = static_cast<int16_t>(i);
  }

  const size_t newIdx = profileCount;
  rowItems_[newIdx].label = tr(STR_PROFILE_NEW);
  if (profileCount >= profiles::kMaxProfiles) {
    rowValues_[newIdx] = tr(STR_PROFILE_FULL);
    rowItems_[newIdx].value = rowValues_[newIdx].c_str();
  }
  rowItems_[newIdx].icon = settingsicons::Sliders;
  rowItems_[newIdx].actionValue = static_cast<int16_t>(newIdx);

  const size_t bootIdx = profileCount + 1;
  rowItems_[bootIdx].label = tr(STR_PROFILE_PROMPT_BOOT);
  rowItems_[bootIdx].toggle = true;
  rowItems_[bootIdx].toggleChecked = reg.promptOnBoot;
  rowItems_[bootIdx].icon = settingsicons::Wake;
  rowItems_[bootIdx].actionValue = static_cast<int16_t>(bootIdx);

  const size_t wakeIdx = profileCount + 2;
  rowItems_[wakeIdx].label = tr(STR_PROFILE_LOCK_WAKE);
  rowItems_[wakeIdx].toggle = true;
  rowItems_[wakeIdx].toggleChecked = reg.lockOnWake;
  rowItems_[wakeIdx].icon = settingsicons::Lock;
  rowItems_[wakeIdx].actionValue = static_cast<int16_t>(wakeIdx);
}

void ProfileManageActivity::buildScreen(UiScreen& screen) {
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

void ProfileManageActivity::activateIndex(const int index) {
  if (optionPopup_.isActive() || index < 0 || index >= listCount()) return;
  app.clearTapFlash();

  const int profileCount = static_cast<int>(profiles_.size());
  if (index < profileCount) {
    openProfileActions(profiles_[static_cast<size_t>(index)]);
    return;
  }

  if (index == profileCount) {
    if (profiles_.size() < profiles::kMaxProfiles) {
      startCreateProfile();
    }
    return;
  }

  auto& mgr = profiles::Manager::getInstance();
  if (index == profileCount + 1) {
    mgr.setPromptOnBoot(!mgr.registry().promptOnBoot);
    rebuildRows();
    requestUpdate();
    return;
  }

  if (index == profileCount + 2) {
    mgr.setLockOnWake(!mgr.registry().lockOnWake);
    rebuildRows();
    requestUpdate();
    return;
  }
}

void ProfileManageActivity::openProfileActions(const profiles::ProfileEntry& entry) {
  const auto& mgr = profiles::Manager::getInstance();
  const bool isActive = std::strcmp(entry.id, mgr.activeProfile().id) == 0;
  const bool isDefault = std::strcmp(entry.id, "default") == 0;
  const bool hasPin = entry.hasPin();

  enum class Action { Switch, Rename, SetOrChangePin, RemovePin, Delete };
  std::vector<std::string> labels;
  std::vector<Action> actions;

  if (!isActive) {
    labels.emplace_back(tr(STR_PROFILE_SWITCH_TO));
    actions.push_back(Action::Switch);
  }
  labels.emplace_back(tr(STR_PROFILE_RENAME));
  actions.push_back(Action::Rename);
  labels.emplace_back(hasPin ? tr(STR_PROFILE_CHANGE_PIN) : tr(STR_PROFILE_SET_PIN));
  actions.push_back(Action::SetOrChangePin);
  if (hasPin) {
    labels.emplace_back(tr(STR_PROFILE_REMOVE_PIN));
    actions.push_back(Action::RemovePin);
  }
  if (!isDefault) {
    labels.emplace_back(tr(STR_PROFILE_DELETE));
    actions.push_back(Action::Delete);
  }

  const profiles::ProfileEntry copy = entry;
  const char* shownName = profiles::displayName(entry);
  optionPopup_.show(shownName, nullptr, labels, 0, [this, copy, actions](int idx) {
    if (idx < 0 || idx >= static_cast<int>(actions.size())) return;
    const Action act = actions[static_cast<size_t>(idx)];
    const std::string id = copy.id;
    const std::string name = profiles::displayName(copy);
    switch (act) {
      case Action::Switch:
        withVerifiedPin(copy, [id] { profiles::Manager::getInstance().switchToProfile(id.c_str()); });
        break;
      case Action::Rename:
        withVerifiedPin(copy, [this, id, name] { startRenameProfile(id, name); });
        break;
      case Action::SetOrChangePin:
        withVerifiedPin(copy, [this, id, name] { startSetPin(id, name); });
        break;
      case Action::RemovePin:
        withVerifiedPin(copy, [this, id] {
          profiles::Manager::getInstance().setProfilePin(id.c_str(), "");
          rebuildRows();
          requestUpdate();
        });
        break;
      case Action::Delete:
        withVerifiedPin(copy, [this, id, name] { confirmDeleteProfile(id, name); });
        break;
    }
  });
  requestUpdate();
}

void ProfileManageActivity::withVerifiedPin(const profiles::ProfileEntry& entry, std::function<void()> onVerified) {
  if (!entry.hasPin()) {
    onVerified();
    return;
  }
  auto pinActivity = makeUniqueNoThrow<PinEntryActivity>(renderer, mappedInput, PinEntryActivity::Mode::Verify,
                                                       profiles::displayName(entry), entry.id);
  if (!pinActivity) return;
  startActivityForResult(std::move(pinActivity), [this, onVerified = std::move(onVerified)](const ActivityResult& res) {
    if (!res.isCancelled) {
      onVerified();
    } else {
      requestUpdate();
    }
  });
}

void ProfileManageActivity::startCreateProfile() {
  auto kb = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_PROFILE_NAME_PROMPT), "",
                                                   profiles::kMaxNameLen, InputType::Text);
  if (!kb) return;
  startActivityForResult(std::move(kb), [this](const ActivityResult& nameRes) {
    if (nameRes.isCancelled) {
      requestUpdate();
      return;
    }
    const std::string rawName = std::get<KeyboardResult>(nameRes.data).text;
    char cleanName[profiles::kMaxNameLen + 1];
    if (!profiles::sanitizeName(rawName.c_str(), cleanName, sizeof(cleanName))) {
      requestUpdate();
      return;
    }
    const std::string name = cleanName;
    auto askPin = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, name, tr(STR_PROFILE_SET_PIN_ASK),
                                                        tr(STR_STATE_OFF), tr(STR_PROFILE_SET_PIN));
    if (!askPin) return;
    startActivityForResult(std::move(askPin), [this, name](const ActivityResult& pinAskRes) {
      auto finishCreate = [this, name](const std::string& pin) {
        std::string newId;
        if (!profiles::Manager::getInstance().createProfile(name.c_str(), pin.c_str(), newId)) {
          requestUpdate();
          return;
        }
        rebuildRows();
        auto askSwitch = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, name,
                                                               tr(STR_PROFILE_SWITCH_NOW_ASK), tr(STR_NO), tr(STR_YES));
        if (!askSwitch) {
          requestUpdate();
          return;
        }
        startActivityForResult(std::move(askSwitch), [this, newId](const ActivityResult& swRes) {
          if (!swRes.isCancelled) {
            profiles::Manager::getInstance().switchToProfile(newId.c_str());
            return;
          }
          requestUpdate();
        });
      };

      if (pinAskRes.isCancelled) {
        finishCreate("");
        return;
      }
      auto pinAct = makeUniqueNoThrow<PinEntryActivity>(renderer, mappedInput, PinEntryActivity::Mode::Create, name);
      if (!pinAct) {
        requestUpdate();
        return;
      }
      startActivityForResult(std::move(pinAct), [this, finishCreate](const ActivityResult& pinRes) {
        if (pinRes.isCancelled) {
          requestUpdate();
          return;
        }
        finishCreate(std::get<KeyboardResult>(pinRes.data).text);
      });
    });
  });
}

void ProfileManageActivity::startRenameProfile(const std::string& id, const std::string& currentName) {
  auto kb = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_PROFILE_NAME_PROMPT), currentName,
                                                   profiles::kMaxNameLen, InputType::Text);
  if (!kb) return;
  startActivityForResult(std::move(kb), [this, id](const ActivityResult& res) {
    if (!res.isCancelled) {
      const std::string newName = std::get<KeyboardResult>(res.data).text;
      profiles::Manager::getInstance().renameProfile(id.c_str(), newName.c_str());
      rebuildRows();
    }
    requestUpdate();
  });
}

void ProfileManageActivity::startSetPin(const std::string& id, const std::string& profileName) {
  auto pinAct = makeUniqueNoThrow<PinEntryActivity>(renderer, mappedInput, PinEntryActivity::Mode::Create, profileName);
  if (!pinAct) return;
  startActivityForResult(std::move(pinAct), [this, id](const ActivityResult& res) {
    if (!res.isCancelled) {
      const std::string pin = std::get<KeyboardResult>(res.data).text;
      profiles::Manager::getInstance().setProfilePin(id.c_str(), pin.c_str());
      rebuildRows();
    }
    requestUpdate();
  });
}

void ProfileManageActivity::confirmDeleteProfile(const std::string& id, const std::string& profileName) {
  auto confirm = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, profileName,
                                                       tr(STR_PROFILE_DELETE_CONFIRM), tr(STR_CANCEL), tr(STR_DELETE));
  if (!confirm) return;
  startActivityForResult(std::move(confirm), [this, id](const ActivityResult& res) {
    if (!res.isCancelled) {
      profiles::Manager::getInstance().deleteProfile(id.c_str());
      rebuildRows();
    }
    requestUpdate();
  });
}
