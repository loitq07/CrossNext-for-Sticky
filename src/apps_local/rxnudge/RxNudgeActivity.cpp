// Ported from RxNudge (MIT License)
#include "RxNudgeActivity.h"

#include <Arduino.h>
#include <HalClock.h>
#include <HalStorage.h>
#include <I18n.h>
#include <esp_timer.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "../../HapticFeedback.h"
#include "../../MappedInputManager.h"
#include "../Shelf.h"
#include "../ui/PixelMenuTheme.h"
#include "../ui/ToyboxFonts.h"
#include "app_core/app_model.h"
#include "core/civil.h"
#include "core/clock.h"
#include "core/codec.h"
#include "core/demo_data.h"
#include "core/dose_log.h"
#include "core/json.h"
#include "core/presets.h"

namespace {

constexpr char kTag[] = "RxNudge";
constexpr char kDbPath[] = "/.crosspoint/rxnudge/db.json";
constexpr char kLogPath[] = "/.crosspoint/rxnudge/log.jsonl";
constexpr int kW = 480;
constexpr int kH = 800;

class SystemClock final : public core::IClock {
 public:
  int64_t nowUtc() const override {
    time_t now = std::time(nullptr);
    if (now < 1700000000L) return 1781524800LL;  // Safe fallback if RTC unsynced
    return static_cast<int64_t>(now);
  }
};

class StorageLogSink final : public core::IDoseLogSink {
 public:
  bool append(const core::DoseLogEntry& e) override {
    if (!Storage.ready()) return false;
    Storage.ensureDirectoryExists("/.crosspoint");
    Storage.ensureDirectoryExists("/.crosspoint/rxnudge");
    const std::string line = core::encodeLogEntry(e).dump(false) + "\n";
    HalFile f;
    if (!Storage.openFileForAppend(kTag, kLogPath, f)) return false;
    f.write(reinterpret_cast<const uint8_t*>(line.data()), line.size());
    f.close();
    return true;
  }
};

enum class View : uint8_t { Today = 0, Prn, History, AddQuick };
enum class Modal : uint8_t { None = 0, Users, MedEditor, TextInput };
enum class EditTarget : uint8_t { NewUser = 0, RenameUser, MedName, MedDose };

std::string trimCopy(const std::string& in) {
  size_t b = 0;
  while (b < in.size() && in[b] == ' ') ++b;
  size_t e = in.size();
  while (e > b && in[e - 1] == ' ') --e;
  return in.substr(b, e - b);
}

std::string makeInitials(const std::string& name) {
  std::string out;
  bool wordStart = true;
  for (unsigned char c : name) {
    if (c == ' ') {
      wordStart = true;
      continue;
    }
    if (wordStart) {
      out.push_back(static_cast<char>(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c));
      wordStart = false;
      if (out.size() >= 2) break;
    }
  }
  if (out.empty()) out = "U";
  return out;
}

const char* stateShort(app::RowState s) {
  switch (s) {
    case app::RowState::Due:
      return tr(STR_RX_STATE_DUE);
    case app::RowState::Snoozed:
      return tr(STR_RX_STATE_SNOOZE);
    case app::RowState::Taken:
      return tr(STR_RX_STATE_TAKEN);
    case app::RowState::TakenLate:
      return tr(STR_RX_STATE_LATE);
    case app::RowState::Skipped:
      return tr(STR_RX_STATE_SKIP);
    case app::RowState::Missed:
      return tr(STR_RX_STATE_MISSED);
    default:
      return tr(STR_RX_STATE_WAIT);
  }
}

bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

}  // namespace

struct RxNudgeActivity::Impl {
  SystemClock clock;
  StorageLogSink sink;
  core::Database db;
  std::unique_ptr<app::AppModel> model;

  View view = View::Today;
  Modal modal = Modal::None;
  Modal returnModal = Modal::None;
  EditTarget editTarget = EditTarget::NewUser;
  int profIdx = 0;
  int editProfIdx = 0;
  int userScroll = 0;
  int selectedRow = 0;
  int scroll = 0;
  int quickIdx = 0;
  int medScroll = 0;
  bool showMyMeds = false;
  bool dirtyDb = false;
  bool fullRefresh = true;
  uint32_t lastTickMs = 0;

  // Custom medication editor draft
  std::string draftMedName;
  std::string draftMedDose = tr(STR_RX_DEFAULT_DOSE);
  core::ScheduleTemplate draftMedTpl = core::ScheduleTemplate::OnceMorning;

  // Inline OSK state
  std::string inputBuf;
  std::string inputTitle;
  size_t inputMaxLen = 28;
  bool oskShift = true;
  bool oskNum = false;

  void load() {
    bool loaded = false;
    std::string raw;
    if (Storage.readFileToString(kTag, kDbPath, 65536, raw)) {
      core::JsonValue root;
      if (core::parseJson(raw, root)) {
        std::string err;
        if (core::decodeDatabase(root, db, &err)) {
          loaded = true;
        }
      }
    }
    core::PosixTz tz;
    core::parsePosixTz(db.settings.tz, tz);
    if (!loaded || db.profiles.empty()) {
      const int32_t today = core::utcToLocal(tz, clock.nowUtc()).days;
      db = core::makeDemoDatabase(today);
      core::parsePosixTz(db.settings.tz, tz);
      dirtyDb = true;
    }
    model.reset(new app::AppModel(clock, db, &sink));

    std::vector<core::DoseLogEntry> logs;
    std::string logRaw;
    if (Storage.readFileToString(kTag, kLogPath, 131072, logRaw)) {
      size_t pos = 0;
      while (pos < logRaw.size()) {
        size_t eol = logRaw.find('\n', pos);
        if (eol == std::string::npos) eol = logRaw.size();
        const std::string line = logRaw.substr(pos, eol - pos);
        pos = eol + 1;
        if (line.empty()) continue;
        core::JsonValue j;
        core::DoseLogEntry e;
        if (core::parseJson(line, j) && core::decodeLogEntry(j, e)) {
          logs.push_back(std::move(e));
        }
      }
    } else if (!loaded) {
      logs = core::makeDemoLog(db, tz, clock.nowUtc(), 7);
    }
    model->setRecentLog(logs);
    model->startEngine(clock.nowUtc());
    model->process();
  }

  void saveDb() {
    if (!dirtyDb || !Storage.ready()) return;
    Storage.ensureDirectoryExists("/.crosspoint");
    Storage.ensureDirectoryExists("/.crosspoint/rxnudge");
    const std::string json = core::encodeDatabase(db).dump(false);
    HalFile f;
    if (Storage.openFileForWrite(kTag, kDbPath, f)) {
      f.write(reinterpret_cast<const uint8_t*>(json.data()), json.size());
      f.close();
    }
    dirtyDb = false;
  }

  uint8_t activeProfileId() const {
    if (db.profiles.empty()) return 1;
    return db.profiles[std::clamp(profIdx, 0, static_cast<int>(db.profiles.size()) - 1)].id;
  }

  void openInput(EditTarget target, const char* title, const std::string& initial, size_t maxLen, bool startNum,
                 Modal backModal) {
    editTarget = target;
    inputTitle = title;
    inputBuf = initial;
    inputMaxLen = maxLen;
    oskNum = startNum;
    oskShift = initial.empty();
    returnModal = backModal;
    modal = Modal::TextInput;
    fullRefresh = true;
  }

  void commitAndRefresh() {
    dirtyDb = true;
    saveDb();
    model->process();
  }

  void addCustomMedication(uint8_t pid, const std::string& name, const std::string& dose, core::ScheduleTemplate tpl) {
    core::Medication m;
    m.id = core::nextMedicationId(db);
    m.profileId = pid;
    m.name = name;
    m.doseText = dose.empty() ? tr(STR_RX_FALLBACK_DOSE) : dose;
    m.startDay = model->today();
    core::applyScheduleTemplate(m, tpl);
    db.meds.push_back(std::move(m));
    commitAndRefresh();
  }

  void deleteProfileAt(int idx) {
    if (db.profiles.size() <= 1 || idx < 0 || idx >= static_cast<int>(db.profiles.size())) return;
    const uint8_t removedId = db.profiles[idx].id;
    db.profiles.erase(db.profiles.begin() + idx);
    db.meds.erase(std::remove_if(db.meds.begin(), db.meds.end(),
                                 [removedId](const core::Medication& m) { return m.profileId == removedId; }),
                  db.meds.end());
    profIdx = std::clamp(profIdx, 0, static_cast<int>(db.profiles.size()) - 1);
    if (userScroll > 0 && userScroll >= static_cast<int>(db.profiles.size())) {
      userScroll = std::max(0, static_cast<int>(db.profiles.size()) - 1);
    }
    selectedRow = 0;
    scroll = 0;
    commitAndRefresh();
  }

  void deleteMedicationById(uint16_t medId) {
    const size_t before = db.meds.size();
    db.meds.erase(
        std::remove_if(db.meds.begin(), db.meds.end(), [medId](const core::Medication& m) { return m.id == medId; }),
        db.meds.end());
    if (db.meds.size() != before) {
      selectedRow = 0;
      scroll = 0;
      commitAndRefresh();
    }
  }

  std::vector<const core::Medication*> medsForProfile(uint8_t pid) const {
    std::vector<const core::Medication*> out;
    for (const auto& m : db.meds) {
      if (m.profileId == pid) out.push_back(&m);
    }
    return out;
  }

  void commitInput() {
    const std::string val = trimCopy(inputBuf);
    if (editTarget == EditTarget::NewUser) {
      const uint8_t nextId = core::nextProfileId(db);
      if (nextId != 0) {
        core::Profile np;
        np.id = nextId;
        np.name = val.empty() ? ("User " + std::to_string(nextId)) : val;
        np.initials = makeInitials(np.name);
        db.profiles.push_back(std::move(np));
        profIdx = static_cast<int>(db.profiles.size()) - 1;
        selectedRow = 0;
        scroll = 0;
        commitAndRefresh();
      }
      modal = returnModal;
    } else if (editTarget == EditTarget::RenameUser) {
      if (!val.empty() && editProfIdx >= 0 && editProfIdx < static_cast<int>(db.profiles.size())) {
        db.profiles[editProfIdx].name = val;
        db.profiles[editProfIdx].initials = makeInitials(val);
        commitAndRefresh();
      }
      modal = returnModal;
    } else if (editTarget == EditTarget::MedName) {
      draftMedName = val;
      modal = Modal::MedEditor;
    } else if (editTarget == EditTarget::MedDose) {
      draftMedDose = val;
      modal = Modal::MedEditor;
    }
    fullRefresh = true;
  }
};

RxNudgeActivity::RxNudgeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("RxNudge", renderer, mappedInput) {}

RxNudgeActivity::~RxNudgeActivity() = default;

std::unique_ptr<Activity> RxNudgeActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return std::unique_ptr<Activity>(new (std::nothrow) RxNudgeActivity(renderer, mappedInput));
}

void RxNudgeActivity::onEnter() {
  Activity::onEnter();
  savedOrientation_ = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Portrait);
  toybox::ensureFonts(renderer);
  impl_.reset(new Impl());
  impl_->load();
  impl_->lastTickMs = millis();
  requestUpdate();
}

void RxNudgeActivity::prepareForSleep() {
  if (impl_) impl_->saveDb();
}

void RxNudgeActivity::onExit() {
  prepareForSleep();
  impl_.reset();
  renderer.setOrientation(savedOrientation_);
  Activity::onExit();
}

void RxNudgeActivity::loop() {
  if (!impl_ || !impl_->model) return;

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (impl_->modal == Modal::TextInput) {
      impl_->modal = impl_->returnModal;
      impl_->fullRefresh = true;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (impl_->modal != Modal::None) {
      impl_->modal = Modal::None;
      impl_->fullRefresh = true;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    shelf::leave(renderer, mappedInput);
    return;
  }

  if (millis() - impl_->lastTickMs >= 15000) {
    impl_->lastTickMs = millis();
    if (!impl_->model->process().empty()) requestUpdate();
  }

  if (impl_->modal == Modal::None) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
      impl_->selectedRow = std::max(0, impl_->selectedRow - 1);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
      impl_->selectedRow++;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
  }

  int tx = 0, ty = 0;
  if (!mappedInput.wasScreenTapped(tx, ty)) return;
  if (inRect(tx, ty, 0, 0, 100, 64)) {
    haptic_feedback::touchAction();
    if (impl_->modal == Modal::TextInput) {
      impl_->modal = impl_->returnModal;
      impl_->fullRefresh = true;
      requestUpdate();
      return;
    }
    if (impl_->modal != Modal::None) {
      impl_->modal = Modal::None;
      impl_->fullRefresh = true;
      requestUpdate();
      return;
    }
    shelf::leave(renderer, mappedInput);
    return;
  }

  const uint8_t pid = impl_->activeProfileId();

  // Inline touch OSK modal
  if (impl_->modal == Modal::TextInput) {
    static constexpr const char* kAlphaRows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    static constexpr const char* kSymRows[3] = {"1234567890", "-/.,+%():", " !?&_@#*="};
    const char* const* rows = impl_->oskNum ? kSymRows : kAlphaRows;
    for (int r = 0; r < 3; ++r) {
      const int ky = 430 + r * 66;
      const int len = static_cast<int>(std::strlen(rows[r]));
      const int kw = (kW - 16) / 10;
      const int x0 = (kW - len * kw) / 2;
      if (ty >= ky && ty < ky + 58) {
        for (int c = 0; c < len; ++c) {
          if (tx >= x0 + c * kw && tx < x0 + (c + 1) * kw) {
            char ch = rows[r][c];
            if (!impl_->oskNum && impl_->oskShift && ch >= 'a' && ch <= 'z') {
              ch = static_cast<char>(ch - 'a' + 'A');
              impl_->oskShift = false;
            }
            if (impl_->inputBuf.size() < impl_->inputMaxLen) impl_->inputBuf.push_back(ch);
            haptic_feedback::touchAction();
            requestUpdate();
            return;
          }
        }
      }
    }
    if (inRect(tx, ty, 12, 632, 86, 62)) {
      impl_->oskNum = !impl_->oskNum;
    } else if (inRect(tx, ty, 104, 632, 86, 62)) {
      impl_->oskShift = !impl_->oskShift;
    } else if (inRect(tx, ty, 196, 632, 174, 62)) {
      if (impl_->inputBuf.size() < impl_->inputMaxLen) impl_->inputBuf.push_back(' ');
    } else if (inRect(tx, ty, 376, 632, 92, 62)) {
      if (!impl_->inputBuf.empty()) impl_->inputBuf.pop_back();
    } else if (inRect(tx, ty, 12, 706, 134, 68)) {
      impl_->modal = impl_->returnModal;
      impl_->fullRefresh = true;
    } else if (inRect(tx, ty, 154, 706, 114, 68)) {
      impl_->inputBuf.clear();
      impl_->oskShift = true;
    } else if (inRect(tx, ty, 276, 706, 192, 68)) {
      impl_->commitInput();
    }
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }

  // Users manager modal (switch, rename, delete, add)
  if (impl_->modal == Modal::Users) {
    const int nProf = static_cast<int>(impl_->db.profiles.size());
    for (int i = 0; i < 6 && i + impl_->userScroll < nProf; ++i) {
      const int idx = i + impl_->userScroll;
      const int ry = 178 + i * 74;
      if (inRect(tx, ty, 28, ry, 246, 64)) {
        impl_->profIdx = idx;
        impl_->selectedRow = 0;
        impl_->scroll = 0;
        impl_->modal = Modal::None;
        impl_->fullRefresh = true;
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
      if (inRect(tx, ty, 280, ry, 84, 64)) {
        impl_->editProfIdx = idx;
        impl_->openInput(EditTarget::RenameUser, tr(STR_RX_RENAME_USER), impl_->db.profiles[idx].name, 20, false, Modal::Users);
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
      if (nProf > 1 && inRect(tx, ty, 372, ry, 80, 64)) {
        impl_->deleteProfileAt(idx);
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
    }
    if (nProf > 6 && inRect(tx, ty, 28, 636, 48, 56)) {
      impl_->userScroll = std::max(0, impl_->userScroll - 1);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (nProf > 6 && inRect(tx, ty, 82, 636, 48, 56)) {
      impl_->userScroll = std::min(std::max(0, nProf - 6), impl_->userScroll + 1);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 138, 636, 194, 56)) {
      if (core::nextProfileId(impl_->db) != 0) {
        impl_->openInput(EditTarget::NewUser, tr(STR_RX_NEW_USER_NAME), "", 20, false, Modal::Users);
      }
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 340, 636, 112, 56)) {
      impl_->modal = Modal::None;
      impl_->fullRefresh = true;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    return;
  }

  // Custom medication editor modal
  if (impl_->modal == Modal::MedEditor) {
    if (inRect(tx, ty, 28, 178, kW - 56, 68)) {
      impl_->openInput(EditTarget::MedName, tr(STR_RX_MED_NAME), impl_->draftMedName, 32, false, Modal::MedEditor);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 28, 274, kW - 56, 68)) {
      impl_->openInput(EditTarget::MedDose, tr(STR_RX_DOSE_HINT), impl_->draftMedDose, 24, true, Modal::MedEditor);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 28, 370, 68, 68)) {
      const int cnt = static_cast<int>(core::ScheduleTemplate::Count);
      impl_->draftMedTpl = static_cast<core::ScheduleTemplate>((static_cast<int>(impl_->draftMedTpl) + cnt - 1) % cnt);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 96, 370, kW - 124, 68)) {
      const int cnt = static_cast<int>(core::ScheduleTemplate::Count);
      impl_->draftMedTpl = static_cast<core::ScheduleTemplate>((static_cast<int>(impl_->draftMedTpl) + 1) % cnt);
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 28, 540, 272, 70)) {
      const std::string nm = trimCopy(impl_->draftMedName);
      if (!nm.empty()) {
        impl_->addCustomMedication(pid, nm, trimCopy(impl_->draftMedDose), impl_->draftMedTpl);
        impl_->modal = Modal::None;
        impl_->view = (impl_->draftMedTpl == core::ScheduleTemplate::AsNeeded) ? View::Prn : View::Today;
        impl_->fullRefresh = true;
      }
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 312, 540, 140, 70)) {
      impl_->modal = Modal::None;
      impl_->fullRefresh = true;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    return;
  }

  // Bottom 4-tab bar [y=724..800]
  if (ty >= 724) {
    impl_->view = static_cast<View>(std::clamp(tx / (kW / 4), 0, 3));
    impl_->selectedRow = 0;
    impl_->medScroll = 0;
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }

  // Profile pill opens Users manager; + pill opens New User input
  if (inRect(tx, ty, 276, 74, 136, 44)) {
    impl_->userScroll = 0;
    impl_->modal = Modal::Users;
    impl_->fullRefresh = true;
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }
  if (inRect(tx, ty, 420, 74, 44, 44)) {
    if (core::nextProfileId(impl_->db) != 0) {
      impl_->openInput(EditTarget::NewUser, tr(STR_RX_NEW_USER_NAME), "", 20, false, Modal::None);
    }
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }

  if (impl_->view == View::Today) {
    const auto vm = impl_->model->today(pid);
    // Tap a dose row
    for (int i = 0; i < 6 && i + impl_->scroll < static_cast<int>(vm.rows.size()); ++i) {
      if (inRect(tx, ty, 16, 134 + i * 76, kW - 32, 68)) {
        impl_->selectedRow = i + impl_->scroll;
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
    }
    // Action bar [y=616..684]
    if (!vm.rows.empty()) {
      const int idx = std::clamp(impl_->selectedRow, 0, static_cast<int>(vm.rows.size()) - 1);
      const uint64_t evId = vm.rows[idx].eventId;
      if (inRect(tx, ty, 16, 616, 140, 66)) {
        app::DoseCommand cmd;
        cmd.type = app::CommandType::Take;
        cmd.add(evId);
        impl_->model->execute(cmd);
        haptic_feedback::touchAction();
        requestUpdate();
      } else if (inRect(tx, ty, 170, 616, 140, 66)) {
        app::DoseCommand cmd;
        cmd.type = app::CommandType::Snooze;
        cmd.minutes = 10;
        cmd.add(evId);
        impl_->model->execute(cmd);
        haptic_feedback::touchAction();
        requestUpdate();
      } else if (inRect(tx, ty, 324, 616, 140, 66)) {
        app::DoseCommand cmd;
        cmd.type = app::CommandType::Skip;
        cmd.add(evId);
        impl_->model->execute(cmd);
        haptic_feedback::touchAction();
        requestUpdate();
      }
    }
  } else if (impl_->view == View::Prn) {
    const auto vm = impl_->model->prn(pid);
    for (int i = 0; i < 5 && i < static_cast<int>(vm.rows.size()); ++i) {
      if (inRect(tx, ty, 16, 140 + i * 96, kW - 32, 84) && vm.rows[i].allowed) {
        app::DoseCommand cmd;
        cmd.type = app::CommandType::TakePrn;
        cmd.medId = vm.rows[i].medId;
        impl_->model->execute(cmd);
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
    }
  } else if (impl_->view == View::AddQuick) {
    if (inRect(tx, ty, 20, 134, 214, 48)) {
      impl_->draftMedName.clear();
      impl_->draftMedDose = tr(STR_RX_DEFAULT_DOSE);
      impl_->draftMedTpl = core::ScheduleTemplate::OnceMorning;
      impl_->modal = Modal::MedEditor;
      impl_->fullRefresh = true;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 246, 134, 214, 48)) {
      impl_->showMyMeds = !impl_->showMyMeds;
      impl_->medScroll = 0;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }

    if (impl_->showMyMeds) {
      const auto meds = impl_->medsForProfile(pid);
      const int nMed = static_cast<int>(meds.size());
      for (int i = 0; i < 5 && i + impl_->medScroll < nMed; ++i) {
        const int ry = 198 + i * 74;
        if (inRect(tx, ty, kW - 108, ry + 8, 78, 48)) {
          impl_->deleteMedicationById(meds[i + impl_->medScroll]->id);
          if (impl_->medScroll > 0 && impl_->medScroll >= static_cast<int>(impl_->medsForProfile(pid).size())) {
            impl_->medScroll = std::max(0, impl_->medScroll - 1);
          }
          haptic_feedback::touchAction();
          requestUpdate();
          return;
        }
      }
      if (nMed > 5 && inRect(tx, ty, 20, 580, 100, 52)) {
        impl_->medScroll = std::max(0, impl_->medScroll - 5);
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
      if (nMed > 5 && inRect(tx, ty, kW - 120, 580, 100, 52)) {
        impl_->medScroll = std::min(std::max(0, nMed - 5), impl_->medScroll + 5);
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
      return;
    }

    constexpr int kQuickCnt = 4;
    for (int i = 0; i < kQuickCnt; ++i) {
      if (inRect(tx, ty, 20, 198 + i * 74, kW - 40, 64)) {
        impl_->quickIdx = i;
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
    }
    if (inRect(tx, ty, 20, 514, kW - 40, 68)) {
      struct QuickMed {
        const char* name;
        const char* dose;
        core::ScheduleTemplate tpl;
      };
      constexpr QuickMed kTemplates[4] = {
          {"Vitamin D3", "1000 IU", core::ScheduleTemplate::OnceMorning},
          {"Omega-3 Fish Oil", "1 capsule", core::ScheduleTemplate::TwiceDaily},
          {"Ibuprofen (PRN)", "200 mg", core::ScheduleTemplate::AsNeeded},
          {"Magnesium", "400 mg", core::ScheduleTemplate::Bedtime},
      };
      impl_->addCustomMedication(pid, kTemplates[impl_->quickIdx].name, kTemplates[impl_->quickIdx].dose,
                                 kTemplates[impl_->quickIdx].tpl);
      impl_->view = View::Today;
      haptic_feedback::touchAction();
      requestUpdate();
    }
  }
}

void RxNudgeActivity::render(RenderLock&&) {
  if (!impl_ || !impl_->model) return;
  renderer.clearScreen();
  pixelui::drawHeader(renderer, "RX NUDGE", false);

  const uint8_t pid = impl_->activeProfileId();
  const auto home = impl_->model->home(0, 4);
  renderer.drawText(toybox::kTileFontId, 20, 82, home.clock.c_str(), true);

  std::string profName = tr(STR_RX_PROFILE);
  for (const auto& p : impl_->db.profiles) {
    if (p.id == pid) {
      profName = p.name;
      break;
    }
  }
  renderer.drawRoundedRect(276, 74, 136, 40, 1, 8, true);
  toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                           276 + (136 - renderer.getTextWidth(toybox::kButtonFontId, profName.c_str())) / 2, 74, 40,
                           profName.c_str(), true);
  const bool canAddUser = core::nextProfileId(impl_->db) != 0;
  renderer.drawRoundedRect(420, 74, 44, 40, canAddUser ? 2 : 1, 8, true);
  toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                           420 + (44 - renderer.getTextWidth(toybox::kButtonFontId, "+")) / 2, 74, 40, "+", true);

  if (impl_->modal == Modal::TextInput) {
    renderer.drawRoundedRect(12, 122, kW - 24, 668, 2, 8, true);
    renderer.drawText(toybox::kUiFontId, 24, 138, impl_->inputTitle.c_str(), true);
    renderer.drawRoundedRect(24, 174, kW - 48, 72, 2, 8, true);
    const std::string shown = impl_->inputBuf + "|";
    renderer.drawText(toybox::kDisplayFontId, 38, 194, shown.c_str(), true);
    renderer.drawText(toybox::kTileFontId, 24, 262, tr(STR_RX_TAP_SAVE_HINT), true);

    static constexpr const char* kAlphaRows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    static constexpr const char* kSymRows[3] = {"1234567890", "-/.,+%():", " !?&_@#*="};
    const char* const* rows = impl_->oskNum ? kSymRows : kAlphaRows;
    for (int r = 0; r < 3; ++r) {
      const int ky = 430 + r * 66;
      const int len = static_cast<int>(std::strlen(rows[r]));
      const int kw = (kW - 16) / 10;
      const int x0 = (kW - len * kw) / 2;
      for (int c = 0; c < len; ++c) {
        const int kx = x0 + c * kw + 2;
        renderer.drawRoundedRect(kx, ky, kw - 4, 58, 1, 6, true);
        char ch = rows[r][c];
        if (!impl_->oskNum && impl_->oskShift && ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
        char lbl[2] = {ch, 0};
        const int lw = renderer.getTextWidth(toybox::kUiFontId, lbl);
        toybox::drawCapsCentered(renderer, toybox::kUiFontId, kx + (kw - 4 - lw) / 2, ky, 58, lbl, true);
      }
    }
    renderer.drawRoundedRect(12, 632, 86, 62, impl_->oskNum ? 2 : 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 34, 632, 62, impl_->oskNum ? "ABC" : "123", true);
    renderer.drawRoundedRect(104, 632, 86, 62, impl_->oskShift ? 2 : 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 120, 632, 62, "SHIFT", true);
    renderer.drawRoundedRect(196, 632, 174, 62, 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 254, 632, 62, "SPACE", true);
    renderer.drawRoundedRect(376, 632, 92, 62, 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 396, 632, 62, "BKSP", true);

    renderer.drawRoundedRect(12, 706, 134, 68, 1, 8, true);
    const char* cxlLbl = tr(STR_LOTUS_CANCEL);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             12 + (134 - renderer.getTextWidth(toybox::kButtonFontId, cxlLbl)) / 2, 706, 68, cxlLbl,
                             true);
    renderer.drawRoundedRect(154, 706, 114, 68, 1, 8, true);
    const char* clrLbl = tr(STR_LAB_CLEAR);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             154 + (114 - renderer.getTextWidth(toybox::kButtonFontId, clrLbl)) / 2, 706, 68, clrLbl,
                             true);
    renderer.fillRoundedRect(276, 706, 192, 68, 8, Black);
    const char* savLbl = tr(STR_LOTUS_SAVE);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             276 + (192 - renderer.getTextWidth(toybox::kButtonFontId, savLbl)) / 2, 706, 68, savLbl,
                             false);
  } else if (impl_->modal == Modal::Users) {
    renderer.drawRoundedRect(16, 122, kW - 32, 662, 2, 8, true);
    renderer.drawText(toybox::kUiFontId, 28, 138, tr(STR_RX_USERS_HDR), true);
    const int nProf = static_cast<int>(impl_->db.profiles.size());
    for (int i = 0; i < 6 && i + impl_->userScroll < nProf; ++i) {
      const int idx = i + impl_->userScroll;
      const auto& p = impl_->db.profiles[idx];
      const int ry = 178 + i * 74;
      const bool active = (idx == impl_->profIdx);
      renderer.drawRoundedRect(28, ry, 246, 64, active ? 3 : 1, 8, true);
      std::string lbl = p.name;
      if (active) lbl += " *";
      renderer.drawText(toybox::kUiFontId, 40, ry + 18, lbl.c_str(), true);
      renderer.drawRoundedRect(280, ry, 84, 64, 1, 8, true);
      const char* nmLbl = tr(STR_RX_NAME_BTN);
      toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                               280 + (84 - renderer.getTextWidth(toybox::kTileFontId, nmLbl)) / 2, ry, 64, nmLbl, true);
      if (nProf > 1) {
        renderer.drawRoundedRect(372, ry, 80, 64, 1, 8, true);
        const char* dlLbl = tr(STR_RX_DEL_BTN);
        toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                                 372 + (80 - renderer.getTextWidth(toybox::kTileFontId, dlLbl)) / 2, ry, 64, dlLbl,
                                 true);
      }
    }
    if (nProf > 6) {
      renderer.drawRoundedRect(28, 636, 48, 56, 1, 8, true);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId, 46, 636, 56, "<", true);
      renderer.drawRoundedRect(82, 636, 48, 56, 1, 8, true);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId, 100, 636, 56, ">", true);
    }
    if (canAddUser) {
      renderer.drawRoundedRect(138, 636, 194, 56, 2, 8, true);
      const char* nuLbl = tr(STR_RX_NEW_USER_BTN);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                               138 + (194 - renderer.getTextWidth(toybox::kButtonFontId, nuLbl)) / 2, 636, 56, nuLbl,
                               true);
    }
    renderer.fillRoundedRect(340, 636, 112, 56, 8, Black);
    const char* clsLbl = tr(STR_MNOTE_CLOSE_BTN);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             340 + (112 - renderer.getTextWidth(toybox::kButtonFontId, clsLbl)) / 2, 636, 56, clsLbl,
                             false);
  } else if (impl_->modal == Modal::MedEditor) {
    renderer.drawRoundedRect(16, 122, kW - 32, 662, 2, 8, true);
    renderer.drawText(toybox::kUiFontId, 28, 138, tr(STR_RX_NEW_MED_HDR), true);

    renderer.drawRoundedRect(28, 178, kW - 56, 68, 1, 8, true);
    renderer.drawText(toybox::kTileFontId, 40, 186, tr(STR_RX_NAME_EDIT), true);
    renderer.drawText(toybox::kUiFontId, 40, 212,
                      impl_->draftMedName.empty() ? tr(STR_RX_TAP_ENTER_MED) : impl_->draftMedName.c_str(), true);

    renderer.drawRoundedRect(28, 274, kW - 56, 68, 1, 8, true);
    renderer.drawText(toybox::kTileFontId, 40, 282, tr(STR_RX_DOSE_EDIT), true);
    renderer.drawText(toybox::kUiFontId, 40, 308,
                      impl_->draftMedDose.empty() ? tr(STR_RX_FALLBACK_DOSE) : impl_->draftMedDose.c_str(), true);

    renderer.drawRoundedRect(28, 370, kW - 56, 68, 1, 8, true);
    renderer.drawText(toybox::kTileFontId, 104, 378, tr(STR_RX_SCHED_EDIT), true);
    renderer.drawText(toybox::kUiFontId, 104, 404, core::scheduleTemplateName(impl_->draftMedTpl), true);
    renderer.drawRoundedRect(28, 370, 68, 68, 1, 8, true);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId, 56, 370, 68, "<", true);
    renderer.drawRoundedRect(kW - 96, 370, 68, 68, 1, 8, true);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId, kW - 68, 370, 68, ">", true);

    const bool ready = !trimCopy(impl_->draftMedName).empty();
    if (ready) {
      renderer.fillRoundedRect(28, 540, 272, 70, 8, Black);
      const char* smLbl = tr(STR_RX_SAVE_MED);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                               28 + (272 - renderer.getTextWidth(toybox::kButtonFontId, smLbl)) / 2, 540, 70, smLbl,
                               false);
    } else {
      renderer.drawRoundedRect(28, 540, 272, 70, 1, 8, true);
      const char* enLbl = tr(STR_RX_ENTER_NAME);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                               28 + (272 - renderer.getTextWidth(toybox::kButtonFontId, enLbl)) / 2, 540, 70, enLbl,
                               true);
    }
    renderer.drawRoundedRect(312, 540, 140, 70, 1, 8, true);
    const char* cxlLbl = tr(STR_LOTUS_CANCEL);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             312 + (140 - renderer.getTextWidth(toybox::kButtonFontId, cxlLbl)) / 2, 540, 70, cxlLbl,
                             true);
  } else if (impl_->view == View::Today) {
    const auto vm = impl_->model->today(pid);
    char prog[64];
    std::snprintf(prog, sizeof(prog), tr(STR_RX_TODAY_PROG_FORMAT), vm.taken, vm.total);
    renderer.drawText(toybox::kUiFontId, 20, 102, prog, true);

    if (vm.rows.empty()) {
      renderer.drawText(toybox::kUiFontId, 20, 260, tr(STR_RX_NO_DOSES_TODAY), true);
    } else {
      impl_->selectedRow = std::clamp(impl_->selectedRow, 0, static_cast<int>(vm.rows.size()) - 1);
      if (impl_->selectedRow < impl_->scroll) impl_->scroll = impl_->selectedRow;
      if (impl_->selectedRow >= impl_->scroll + 6) impl_->scroll = impl_->selectedRow - 5;

      for (int i = 0; i < 6 && i + impl_->scroll < static_cast<int>(vm.rows.size()); ++i) {
        const auto& r = vm.rows[i + impl_->scroll];
        const int ry = 136 + i * 76;
        const bool sel = (i + impl_->scroll == impl_->selectedRow);
        renderer.drawRoundedRect(16, ry, kW - 32, 68, sel ? 3 : 1, 8, true);
        renderer.drawText(toybox::kButtonFontId, 28, ry + 8, r.time.c_str(), true);
        renderer.drawText(toybox::kUiFontId, 112, ry + 8, r.med.c_str(), true);
        renderer.drawText(toybox::kTileFontId, 112, ry + 40, r.dose.c_str(), true);

        const char* st = stateShort(r.state);
        const int sw = renderer.getTextWidth(toybox::kButtonFontId, st);
        renderer.drawText(toybox::kButtonFontId, kW - 30 - sw, ry + 22, st, true);
      }

      // Action buttons
      renderer.fillRoundedRect(16, 616, 140, 66, 10, Black);
      const char* takeLbl = tr(STR_RX_TAKE_BTN);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                               16 + (140 - renderer.getTextWidth(toybox::kButtonFontId, takeLbl)) / 2, 616, 66, takeLbl,
                               false);
      renderer.drawRoundedRect(170, 616, 140, 66, 2, 10, true);
      const char* snzLbl = tr(STR_RX_SNOOZE_BTN);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                               170 + (140 - renderer.getTextWidth(toybox::kButtonFontId, snzLbl)) / 2, 616, 66, snzLbl,
                               true);
      renderer.drawRoundedRect(324, 616, 140, 66, 2, 10, true);
      const char* skipLbl = tr(STR_RX_SKIP_BTN);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                               324 + (140 - renderer.getTextWidth(toybox::kButtonFontId, skipLbl)) / 2, 616, 66,
                               skipLbl, true);
    }
  } else if (impl_->view == View::Prn) {
    const auto vm = impl_->model->prn(pid);
    renderer.drawText(toybox::kDisplayFontId, 20, 108, tr(STR_RX_PRN_HDR), true);
    if (vm.rows.empty()) {
      renderer.drawText(toybox::kUiFontId, 20, 220, tr(STR_RX_PRN_EMPTY), true);
    } else {
      for (int i = 0; i < 5 && i < static_cast<int>(vm.rows.size()); ++i) {
        const auto& r = vm.rows[i];
        const int ry = 156 + i * 96;
        renderer.drawRoundedRect(16, ry, kW - 32, 84, r.allowed ? 2 : 1, 10, true);
        renderer.drawText(toybox::kUiFontId, 30, ry + 12, (r.med + " (" + r.dose + ")").c_str(), true);
        renderer.drawText(toybox::kTileFontId, 30, ry + 48, r.status.c_str(), true);
      }
    }
  } else if (impl_->view == View::History) {
    const auto vm = impl_->model->history(pid, app::HistoryMode::Week, impl_->model->today(), true);
    renderer.drawText(toybox::kDisplayFontId, 20, 112, tr(STR_RX_ADH_HDR), true);
    char b[80];
    std::snprintf(b, sizeof(b), tr(STR_RX_ADH_STREAK_FORMAT), vm.percent, vm.streak);
    renderer.drawText(toybox::kUiFontId, 20, 166, b, true);
    std::snprintf(b, sizeof(b), tr(STR_RX_ADH_COUNTS_FORMAT), vm.onTime, vm.late, vm.skipped, vm.missed);
    renderer.drawText(toybox::kButtonFontId, 20, 208, b, true);

    int y = 264;
    for (const auto& pm : vm.perMed) {
      if (y > 670) break;
      renderer.drawRoundedRect(20, y, kW - 40, 56, 1, 8, true);
      renderer.drawText(toybox::kUiFontId, 34, y + 14, pm.med.c_str(), true);
      char pct[24];
      std::snprintf(pct, sizeof(pct), "%d%% (%d/%d)", pm.percent, pm.taken, pm.total);
      const int pw = renderer.getTextWidth(toybox::kButtonFontId, pct);
      renderer.drawText(toybox::kButtonFontId, kW - 36 - pw, y + 18, pct, true);
      y += 66;
    }
  } else if (impl_->view == View::AddQuick) {
    const auto meds = impl_->medsForProfile(pid);
    renderer.drawRoundedRect(20, 134, 214, 48, 2, 8, true);
    const char* cmLbl = tr(STR_RX_CUSTOM_MED_BTN);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             20 + (214 - renderer.getTextWidth(toybox::kButtonFontId, cmLbl)) / 2, 134, 48, cmLbl, true);

    char listLbl[36];
    if (impl_->showMyMeds) {
      std::snprintf(listLbl, sizeof(listLbl), "%s", tr(STR_RX_PRESETS_BTN));
    } else {
      std::snprintf(listLbl, sizeof(listLbl), tr(STR_RX_MY_MEDS_FORMAT), static_cast<int>(meds.size()));
    }
    renderer.drawRoundedRect(246, 134, 214, 48, impl_->showMyMeds ? 2 : 1, 8, true);
    toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                             246 + (214 - renderer.getTextWidth(toybox::kButtonFontId, listLbl)) / 2, 134, 48, listLbl,
                             true);

    if (impl_->showMyMeds) {
      if (meds.empty()) {
        renderer.drawText(toybox::kUiFontId, 24, 240, tr(STR_RX_NO_USER_MEDS), true);
      } else {
        const int nMed = static_cast<int>(meds.size());
        for (int i = 0; i < 5 && i + impl_->medScroll < nMed; ++i) {
          const auto* m = meds[i + impl_->medScroll];
          const int ry = 198 + i * 74;
          renderer.drawRoundedRect(20, ry, kW - 40, 64, 1, 8, true);
          renderer.drawText(toybox::kUiFontId, 32, ry + 8, m->name.c_str(), true);
          renderer.drawText(toybox::kTileFontId, 32, ry + 36, m->doseText.c_str(), true);
          renderer.drawRoundedRect(kW - 108, ry + 8, 78, 48, 1, 6, true);
          const char* dlLbl = tr(STR_RX_DEL_BTN);
          toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                                   (kW - 108) + (78 - renderer.getTextWidth(toybox::kTileFontId, dlLbl)) / 2, ry + 8,
                                   48, dlLbl, true);
        }
        if (nMed > 5) {
          renderer.drawRoundedRect(20, 580, 100, 52, 1, 8, true);
          const char* pvLbl = tr(STR_RX_PREV_BTN);
          toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                                   20 + (100 - renderer.getTextWidth(toybox::kButtonFontId, pvLbl)) / 2, 580, 52, pvLbl,
                                   true);
          renderer.drawRoundedRect(kW - 120, 580, 100, 52, 1, 8, true);
          const char* nxLbl = tr(STR_RX_NEXT_BTN);
          toybox::drawCapsCentered(renderer, toybox::kButtonFontId,
                                   (kW - 120) + (100 - renderer.getTextWidth(toybox::kButtonFontId, nxLbl)) / 2, 580,
                                   52, nxLbl, true);
        }
      }
    } else {
      const char* labels[4] = {
          tr(STR_RX_PRESET_1),
          tr(STR_RX_PRESET_2),
          tr(STR_RX_PRESET_3),
          tr(STR_RX_PRESET_4),
      };
      for (int i = 0; i < 4; ++i) {
        const bool sel = (impl_->quickIdx == i);
        renderer.drawRoundedRect(20, 198 + i * 74, kW - 40, 64, sel ? 3 : 1, 10, true);
        toybox::drawCapsCentered(renderer, toybox::kButtonFontId, 34, 198 + i * 74, 64, labels[i], true);
      }
      renderer.fillRoundedRect(20, 514, kW - 40, 68, 12, Black);
      const char* add = tr(STR_RX_ADD_PRESET);
      toybox::drawCapsCentered(renderer, toybox::kDisplayFontId,
                               (kW - renderer.getTextWidth(toybox::kDisplayFontId, add)) / 2, 514, 68, add, false);
    }
  }

  // Bottom 4-tab bar (hidden during full-screen modals)
  if (impl_->modal == Modal::None) {
    renderer.drawLine(0, 724, kW, 724, true);
    const char* tabs[4] = {tr(STR_RX_TAB_TODAY), tr(STR_RX_TAB_PRN), tr(STR_RX_TAB_STATS), tr(STR_RX_TAB_ADD)};
    for (int i = 0; i < 4; ++i) {
      const int x = i * (kW / 4);
      const bool active = (static_cast<int>(impl_->view) == i);
      if (active) renderer.fillRect(x, 725, kW / 4, 75, true);
      const int tw = renderer.getTextWidth(toybox::kButtonFontId, tabs[i]);
      toybox::drawCapsCentered(renderer, toybox::kButtonFontId, x + (kW / 4 - tw) / 2, 725, 75, tabs[i], !active);
    }
  }

  if (impl_->fullRefresh) {
    impl_->fullRefresh = false;
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}
