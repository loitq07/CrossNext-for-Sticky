// Ported from Sticky MicroNotes (MIT License)
#include "MicroNotesActivity.h"

#include <Arduino.h>
#include <BleKeyboardHost.h>
#include <BlePageTurner.h>
#include <HalStorage.h>
#include <I18n.h>
#include <WiFi.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../../CrossPointSettings.h"
#include "../../HapticFeedback.h"
#include "../../MappedInputManager.h"
#include "../Shelf.h"
#include "../ui/PixelMenuTheme.h"
#include "../ui/ToyboxFonts.h"

namespace {

constexpr char kTag[] = "MicroNotes";
constexpr int kW = 480;
constexpr int kH = 800;
constexpr int kMaxSlots = 10;

bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

int countWords(const std::string& s) {
  int w = 0;
  bool inW = false;
  for (unsigned char ch : s) {
    const bool sp = (ch == ' ' || ch == '\n' || ch == '\t' || ch == '\r');
    if (!sp && !inW) {
      ++w;
      inW = true;
    } else if (sp) {
      inW = false;
    }
  }
  return w;
}

}  // namespace

struct MicroNotesActivity::Impl {
  int slot = 0;
  std::string text;
  bool dirty = false;
  bool showOsk = true;
  bool showBlePicker = false;
  bool shift = true;
  bool bleReady = false;
  bool wasBleScanning = false;
  bool wasBleConnected = false;
  bool fullRefresh = true;
  uint32_t lastBleRetryMs = 0;
  std::string bleStatusMsg;

  bool ensureBleReady() {
    if (WiFi.getMode() != WIFI_MODE_NULL) {
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
    }
    auto& ble = freeink::BleKeyboardHost::getInstance();
    if (ble.isRunning()) {
      bleReady = true;
      return true;
    }
    if (ble.isStopping()) {
      bleturner::stopNow(1200);
    }
    bleReady = ble.begin("StickyMicroNotes");
    if (!bleReady) {
      bleturner::stopNow(1200);
      bleReady = ble.begin("StickyMicroNotes");
    }
    return bleReady;
  }

  struct BleEntry {
    std::string label;
    std::string addr;
    bool paired = false;
  };

  std::vector<BleEntry> collectBleEntries() const {
    auto& ble = freeink::BleKeyboardHost::getInstance();
    std::vector<BleEntry> out;
    auto pushUnique = [&out](const char* addr, const char* name, bool paired, const char* tag) {
      if (!addr || !addr[0] || out.size() >= 5) return;
      for (const auto& existing : out) {
        if (existing.addr == addr) return;
      }
      BleEntry e;
      e.addr = addr;
      e.paired = paired;
      e.label = (name && name[0]) ? name : addr;
      if (tag && tag[0]) {
        e.label += " [";
        e.label += tag;
        e.label += "]";
      }
      out.push_back(std::move(e));
    };

    for (uint8_t i = 0; i < ble.deviceCount(); ++i) {
      const auto& d = ble.device(i);
      if (d.hid) pushUnique(d.addr, d.name, false, "HID");
    }
    for (uint8_t i = 0; i < ble.pairedCount(); ++i) {
      const auto& p = ble.paired(i);
      pushUnique(p.addr, p.name, true, "PAIRED");
    }
    for (uint8_t i = 0; i < ble.deviceCount(); ++i) {
      const auto& d = ble.device(i);
      if (d.connectable && d.hasName) pushUnique(d.addr, d.name, false, "");
    }
    return out;
  }

  void loadSlot(int s) {
    save();
    slot = ((s % kMaxSlots) + kMaxSlots) % kMaxSlots;
    text.clear();
    char path[64];
    std::snprintf(path, sizeof(path), "/.crosspoint/micronotes/note_%d.txt", slot);
    Storage.readFileToString(kTag, path, 32768, text);
    dirty = false;
    fullRefresh = true;
  }

  void save() {
    if (!dirty || !Storage.ready()) return;
    Storage.ensureDirectoryExists("/.crosspoint");
    Storage.ensureDirectoryExists("/.crosspoint/micronotes");
    char path[64];
    std::snprintf(path, sizeof(path), "/.crosspoint/micronotes/note_%d.txt", slot);
    HalFile f;
    if (Storage.openFileForWrite(kTag, path, f)) {
      if (!text.empty()) f.write(reinterpret_cast<const uint8_t*>(text.data()), text.size());
      f.close();
    }
    dirty = false;
  }

  void appendChar(char ch) {
    if (text.size() >= 16384) return;
    text.push_back(ch);
    dirty = true;
  }

  void backspace() {
    if (text.empty()) return;
    text.pop_back();
    dirty = true;
  }
};

MicroNotesActivity::MicroNotesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("MicroNotes", renderer, mappedInput) {}

MicroNotesActivity::~MicroNotesActivity() = default;

std::unique_ptr<Activity> MicroNotesActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return std::unique_ptr<Activity>(new (std::nothrow) MicroNotesActivity(renderer, mappedInput));
}

void MicroNotesActivity::onEnter() {
  Activity::onEnter();
  savedOrientation_ = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Portrait);
  toybox::ensureFonts(renderer);

  impl_.reset(new Impl());
  impl_->loadSlot(0);
  impl_->ensureBleReady();
  requestUpdate();
}

void MicroNotesActivity::prepareForSleep() {
  if (impl_) impl_->save();
}

void MicroNotesActivity::onExit() {
  prepareForSleep();
  auto& ble = freeink::BleKeyboardHost::getInstance();
  if (ble.isRunning()) {
    if (ble.isScanning()) ble.stopScan();
    if (!SETTINGS.ble.enabled) ble.end(300);
  }
  impl_.reset();
  renderer.setOrientation(savedOrientation_);
  Activity::onExit();
}

void MicroNotesActivity::loop() {
  if (!impl_) return;

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    shelf::leave(renderer, mappedInput);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    impl_->loadSlot(impl_->slot - 1);
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    impl_->loadSlot(impl_->slot + 1);
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }

  auto& ble = freeink::BleKeyboardHost::getInstance();
  if (!impl_->bleReady && millis() - impl_->lastBleRetryMs >= 400) {
    impl_->lastBleRetryMs = millis();
    if (impl_->ensureBleReady()) requestUpdate();
  }
  if (impl_->bleReady) {
    ble.poll();
    char errBuf[64] = {};
    if (ble.takeConnectFailure(errBuf, sizeof(errBuf)) && errBuf[0]) {
      impl_->bleStatusMsg = errBuf;
      requestUpdate();
    }
    const bool scanningNow = ble.isScanning();
    const bool connectedNow = ble.isConnected();
    if (scanningNow != impl_->wasBleScanning || connectedNow != impl_->wasBleConnected) {
      impl_->wasBleScanning = scanningNow;
      impl_->wasBleConnected = connectedNow;
      if (connectedNow && impl_->showBlePicker) {
        impl_->showBlePicker = false;
        impl_->fullRefresh = true;
      }
      requestUpdate();
    }
    freeink::KeyEvent ev{};
    bool changed = false;
    while (ble.popKey(ev)) {
      if (ev.ch >= 32 && ev.ch < 127) {
        impl_->appendChar(ev.ch);
        changed = true;
      } else if (ev.special == freeink::SpecialKey::Enter) {
        impl_->appendChar('\n');
        changed = true;
      } else if (ev.special == freeink::SpecialKey::Backspace) {
        impl_->backspace();
        changed = true;
      } else if (ev.special == freeink::SpecialKey::Tab) {
        impl_->appendChar(' ');
        impl_->appendChar(' ');
        changed = true;
      }
    }
    if (changed) requestUpdate();
  }

  int tx = 0, ty = 0;
  if (!mappedInput.wasScreenTapped(tx, ty)) return;
  if (inRect(tx, ty, 0, 0, 100, 64)) {
    haptic_feedback::touchAction();
    shelf::leave(renderer, mappedInput);
    return;
  }

  // Toolbar [y=64..116]: < | Slot | > | BLE Scan | SAVE | KB
  if (inRect(tx, ty, 12, 66, 48, 46)) {
    impl_->loadSlot(impl_->slot - 1);
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }
  if (inRect(tx, ty, 134, 66, 48, 46)) {
    impl_->loadSlot(impl_->slot + 1);
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }
  if (inRect(tx, ty, 190, 66, 98, 46)) {
    impl_->showBlePicker = !impl_->showBlePicker;
    impl_->fullRefresh = true;
    impl_->bleStatusMsg.clear();
    if (impl_->showBlePicker && impl_->ensureBleReady() && !ble.isConnected() && !ble.isScanning()) {
      ble.startScan(10000);
    } else if (impl_->showBlePicker && !impl_->bleReady) {
      impl_->bleStatusMsg = tr(STR_MNOTE_BLE_INIT_ERR);
    }
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }
  if (impl_->showBlePicker) {
    const auto entries = impl_->collectBleEntries();
    for (size_t i = 0; i < entries.size(); ++i) {
      if (inRect(tx, ty, 28, 178 + static_cast<int>(i) * 52, kW - 56, 46)) {
        if (impl_->ensureBleReady()) {
          if (!ble.connect(entries[i].addr.c_str())) {
            impl_->bleStatusMsg = tr(STR_MNOTE_BLE_CONN_ERR);
          } else {
            impl_->bleStatusMsg.clear();
            impl_->showBlePicker = false;
            impl_->fullRefresh = true;
          }
        }
        haptic_feedback::touchAction();
        requestUpdate();
        return;
      }
    }
    if (inRect(tx, ty, 28, 452, 130, 44)) {
      impl_->bleStatusMsg.clear();
      if (impl_->ensureBleReady()) {
        if (!ble.isScanning()) ble.startScan(10000);
      } else {
        impl_->bleStatusMsg = tr(STR_MNOTE_BLE_RETRY_ERR);
      }
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 174, 452, 146, 44) && impl_->bleReady && (ble.isConnected() || ble.isConnecting())) {
      ble.disconnect();
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    if (inRect(tx, ty, 336, 452, 116, 44)) {
      impl_->showBlePicker = false;
      impl_->fullRefresh = true;
      haptic_feedback::touchAction();
      requestUpdate();
      return;
    }
    return;
  }
  if (inRect(tx, ty, 296, 66, 86, 46)) {
    impl_->save();
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }
  if (inRect(tx, ty, 390, 66, 78, 46)) {
    impl_->showOsk = !impl_->showOsk;
    impl_->fullRefresh = true;
    haptic_feedback::touchAction();
    requestUpdate();
    return;
  }

  // On-screen keyboard [y=520..800]
  if (impl_->showOsk && ty >= 520) {
    static constexpr const char* kRows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    for (int r = 0; r < 3; ++r) {
      const int ky = 524 + r * 66;
      const int len = static_cast<int>(std::strlen(kRows[r]));
      const int kw = (kW - 16) / 10;
      const int x0 = (kW - len * kw) / 2;
      if (ty >= ky && ty < ky + 60) {
        for (int c = 0; c < len; ++c) {
          if (tx >= x0 + c * kw && tx < x0 + (c + 1) * kw) {
            char ch = kRows[r][c];
            if (impl_->shift && ch >= 'a' && ch <= 'z') {
              ch = static_cast<char>(ch - 'a' + 'A');
              impl_->shift = false;
            }
            impl_->appendChar(ch);
            haptic_feedback::touchAction();
            requestUpdate();
            return;
          }
        }
      }
    }
    // Bottom OSK row [y=722..792]: SHIFT | SPACE | BKSP | ENTER
    if (ty >= 722) {
      if (inRect(tx, ty, 8, 722, 86, 66)) {
        impl_->shift = !impl_->shift;
      } else if (inRect(tx, ty, 100, 722, 188, 66)) {
        impl_->appendChar(' ');
      } else if (inRect(tx, ty, 294, 722, 86, 66)) {
        impl_->backspace();
      } else if (inRect(tx, ty, 386, 722, 86, 66)) {
        impl_->appendChar('\n');
        impl_->shift = true;
      }
      haptic_feedback::touchAction();
      requestUpdate();
    }
  }
}

void MicroNotesActivity::render(RenderLock&&) {
  if (!impl_) return;
  renderer.clearScreen();
  pixelui::drawHeader(renderer, tr(STR_MNOTE_TITLE), false);

  auto& ble = freeink::BleKeyboardHost::getInstance();

  // Top action strip
  renderer.drawRoundedRect(12, 66, 48, 46, 1, 6, true);
  toybox::drawCapsCentered(renderer, toybox::kUiFontId, 28, 66, 46, "<", true);
  char sbuf[16];
  std::snprintf(sbuf, sizeof(sbuf), "#%d", impl_->slot + 1);
  toybox::drawCapsCentered(renderer, toybox::kUiFontId, 66 + (62 - renderer.getTextWidth(toybox::kUiFontId, sbuf)) / 2,
                           66, 46, sbuf, true);
  renderer.drawRoundedRect(134, 66, 48, 46, 1, 6, true);
  toybox::drawCapsCentered(renderer, toybox::kUiFontId, 150, 66, 46, ">", true);

  const char* blbl = ble.isConnected()
                         ? tr(STR_MNOTE_BLE_OK)
                         : (ble.isConnecting() ? tr(STR_MNOTE_BLE_CONN)
                                               : (ble.isScanning() ? tr(STR_MNOTE_BLE_SCAN) : tr(STR_MNOTE_BLE_KB)));
  renderer.drawRoundedRect(190, 66, 98, 46, ble.isConnected() ? 2 : 1, 6, true);
  toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                           190 + (98 - renderer.getTextWidth(toybox::kTileFontId, blbl)) / 2, 66, 46, blbl, true);

  if (impl_->dirty) {
    renderer.fillRoundedRect(296, 66, 86, 46, 6, Black);
    const char* saveLbl = tr(STR_MNOTE_SAVE_DIRTY);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                             296 + (86 - renderer.getTextWidth(toybox::kTileFontId, saveLbl)) / 2, 66, 46, saveLbl,
                             false);
  } else {
    renderer.drawRoundedRect(296, 66, 86, 46, 1, 6, true);
    const char* savedLbl = tr(STR_MNOTE_SAVED);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                             296 + (86 - renderer.getTextWidth(toybox::kTileFontId, savedLbl)) / 2, 66, 46, savedLbl,
                             true);
  }

  renderer.drawRoundedRect(390, 66, 78, 46, 1, 6, true);
  const char* keyLbl = impl_->showOsk ? tr(STR_MNOTE_HIDE) : tr(STR_MNOTE_KEYS);
  toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                           390 + (78 - renderer.getTextWidth(toybox::kTileFontId, keyLbl)) / 2, 66, 46, keyLbl, true);

  // Writerdeck text sheet or inline BLE keyboard picker
  if (impl_->showBlePicker) {
    renderer.drawRoundedRect(14, 122, kW - 28, 386, 2, 8, true);
    std::string header = tr(STR_MNOTE_BLE_HDR);
    if (ble.isConnected() && ble.connectedName() && ble.connectedName()[0]) {
      header = std::string(tr(STR_MNOTE_CONNECTED_PREFIX)) + ble.connectedName();
    } else if (ble.isScanning()) {
      header = tr(STR_MNOTE_SCANNING_HDR);
    }
    renderer.drawText(toybox::kUiFontId, 28, 136, header.c_str(), true);

    const auto entries = impl_->collectBleEntries();
    if (entries.empty()) {
      const char* msg = !impl_->bleStatusMsg.empty()
                            ? impl_->bleStatusMsg.c_str()
                            : (ble.isScanning() ? tr(STR_MNOTE_PAIR_HINT) : tr(STR_MNOTE_NO_BLE));
      renderer.drawText(toybox::kUiFontId, 28, 230, msg, true);
    } else {
      for (size_t i = 0; i < entries.size(); ++i) {
        const int ry = 178 + static_cast<int>(i) * 52;
        renderer.drawRoundedRect(28, ry, kW - 56, 46, 1, 6, true);
        renderer.drawText(toybox::kUiFontId, 40, ry + 11, entries[i].label.c_str(), true);
      }
    }

    renderer.drawRoundedRect(28, 452, 130, 44, 2, 6, true);
    const char* scanLbl = tr(STR_MNOTE_SCAN_BTN);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                             28 + (130 - renderer.getTextWidth(toybox::kTileFontId, scanLbl)) / 2, 452, 44, scanLbl,
                             true);
    if (ble.isConnected() || ble.isConnecting()) {
      renderer.drawRoundedRect(174, 452, 146, 44, 1, 6, true);
      const char* discLbl = tr(STR_MNOTE_DISC_BTN);
      toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                               174 + (146 - renderer.getTextWidth(toybox::kTileFontId, discLbl)) / 2, 452, 44, discLbl,
                               true);
    }
    renderer.fillRoundedRect(336, 452, 116, 44, 6, Black);
    const char* clsLbl = tr(STR_MNOTE_CLOSE_BTN);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId,
                             336 + (116 - renderer.getTextWidth(toybox::kTileFontId, clsLbl)) / 2, 452, 44, clsLbl,
                             false);
  } else {
    const int editorBottom = impl_->showOsk ? 512 : 760;
    renderer.drawRoundedRect(14, 122, kW - 28, editorBottom - 122, 1, 8, true);

    int y = 136;
    const int lh = renderer.getLineHeight(toybox::kUiFontId) + 4;
    std::string cur;
    for (size_t i = 0; i <= impl_->text.size() && y + lh < editorBottom - 26; ++i) {
      const char ch = (i < impl_->text.size()) ? impl_->text[i] : '\n';
      if (ch == '\n') {
        renderer.drawText(toybox::kUiFontId, 26, y, cur.c_str(), true);
        if (i == impl_->text.size()) {
          const int cw = renderer.getTextWidth(toybox::kUiFontId, cur.c_str());
          renderer.fillRect(28 + cw, y + 4, 2, lh - 8, true);
        }
        cur.clear();
        y += lh;
      } else {
        cur.push_back(ch);
        if (renderer.getTextWidth(toybox::kUiFontId, cur.c_str()) > kW - 56) {
          const char back = cur.back();
          cur.pop_back();
          renderer.drawText(toybox::kUiFontId, 26, y, cur.c_str(), true);
          cur.clear();
          cur.push_back(back);
          y += lh;
        }
      }
    }

    // Footer status
    char stats[64];
    std::snprintf(stats, sizeof(stats), tr(STR_MNOTE_STATS_FORMAT), countWords(impl_->text),
                  static_cast<unsigned>(impl_->text.size()));
    renderer.drawText(toybox::kTileFontId, 24, editorBottom - 24, stats, true);
  }

  if (impl_->showOsk) {
    static constexpr const char* kRows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    for (int r = 0; r < 3; ++r) {
      const int ky = 524 + r * 66;
      const int len = static_cast<int>(std::strlen(kRows[r]));
      const int kw = (kW - 16) / 10;
      const int x0 = (kW - len * kw) / 2;
      for (int c = 0; c < len; ++c) {
        const int kx = x0 + c * kw + 2;
        renderer.drawRoundedRect(kx, ky, kw - 4, 60, 1, 6, true);
        char lbl[2] = {impl_->shift ? static_cast<char>(kRows[r][c] - 'a' + 'A') : kRows[r][c], 0};
        const int lw = renderer.getTextWidth(toybox::kUiFontId, lbl);
        toybox::drawCapsCentered(renderer, toybox::kUiFontId, kx + (kw - 4 - lw) / 2, ky, 60, lbl, true);
      }
    }
    renderer.drawRoundedRect(8, 722, 86, 66, impl_->shift ? 2 : 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 24, 722, 66, "SHIFT", true);
    renderer.drawRoundedRect(100, 722, 188, 66, 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 162, 722, 66, "SPACE", true);
    renderer.drawRoundedRect(294, 722, 86, 66, 1, 6, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 314, 722, 66, "BKSP", true);
    renderer.fillRoundedRect(386, 722, 86, 66, 6, Black);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, 404, 722, 66, "RET", false);
  }

  if (impl_->fullRefresh) {
    impl_->fullRefresh = false;
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}
