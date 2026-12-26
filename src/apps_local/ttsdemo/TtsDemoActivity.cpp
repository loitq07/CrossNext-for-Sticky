#if CROSSNEXT_TTS_LE
#include "TtsDemoActivity.h"

#include <Arduino.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <new>

#include "../../MappedInputManager.h"
#include "../../components/UITheme.h"
#include "../../fontIds.h"
#include "../Shelf.h"
#include "../ui/PixelMenuTheme.h"
#include "EspeakTts.h"
#include "audio/AudioOutput.h"
#include "audio/LeStatusLine.h"
#include "leaudio/LeAudioRadio.h"

namespace {
using ttsdemo::EspeakTts;

constexpr int kMaxBaseW = 480;
constexpr int kMargin = 20;
constexpr size_t kMaxFileBytes = 4000;
constexpr const char* kFilePath = "/tts.txt";

const char* const kSampleVi =
    "Xin chào. Đây là bản thử đọc văn bản bằng eSpeak, phát qua CrossNext TTS. "
    "Một, hai, ba, bốn, năm.";
const char* const kSampleEn =
    "Hello! This is a text to speech demo, playing on CrossNext TTS. "
    "One, two, three, four, five.";

bool inRect(int px, int py, int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }

const char* ttsStateText(EspeakTts::State s) {
  switch (s) {
    case EspeakTts::State::Off:
      return "Tắt";
    case EspeakTts::State::Loading:
      return "Đang nạp eSpeak...";
    case EspeakTts::State::Ready:
      return "Sẵn sàng";
    case EspeakTts::State::Speaking:
      return "Đang đọc...";
    case EspeakTts::State::Failed:
      return "Lỗi";
  }
  return "";
}

const char* leLineText(audio::LeLine line) {
  switch (line) {
    case audio::LeLine::Unavailable:
      return "Bluetooth không sẵn sàng";
    case audio::LeLine::NotConnected:
      return "Chưa kết nối";
    case audio::LeLine::Looking:
      return "Đang tìm tai nghe...";
    case audio::LeLine::Connecting:
      return "Đang kết nối...";
    case audio::LeLine::Connected:
      return "Đã kết nối";
    case audio::LeLine::ConnectedLeft:
      return "Đã kết nối (tai trái)";
    case audio::LeLine::ConnectedRight:
      return "Đã kết nối (tai phải)";
    case audio::LeLine::Failed:
      return "Kết nối thất bại";
    case audio::LeLine::WifiOff:
      return "Tắt khi Wi-Fi đang bật";
    case audio::LeLine::Reconnecting:
      return "Đang kết nối lại...";
    case audio::LeLine::Lost:
      return "Không tìm thấy tai nghe";
  }
  return "";
}

const char* leRefusalText(audio::LeRefusal r) {
  switch (r) {
    case audio::LeRefusal::NoLc3:
      return "Không hỗ trợ codec LC3";
    case audio::LeRefusal::No48k:
      return "Không hỗ trợ 48 kHz";
    case audio::LeRefusal::No10ms:
      return "Không hỗ trợ khung 10 ms";
    case audio::LeRefusal::FrameSize:
      return "Sai kích thước khung LC3";
    case audio::LeRefusal::Passkey:
      return "Cần nhập mã PIN (chỉ hỗ trợ Just Works)";
    case audio::LeRefusal::NotPairable:
      return "Tai nghe chưa ở chế độ ghép đôi";
    case audio::LeRefusal::None:
      break;
  }
  return "";
}

const char* leActionLabel(audio::LeRowAction act) {
  switch (act) {
    case audio::LeRowAction::Connect:
      return "Kết nối";
    case audio::LeRowAction::Cancel:
      return "Hủy";
    case audio::LeRowAction::Disconnect:
      return "Ngắt";
  }
  return "";
}

void trimUtf8Tail(std::string& s) {
  size_t i = s.size();
  size_t back = 0;
  while (i > 0 && back < 4 && (static_cast<unsigned char>(s[i - 1]) & 0xC0) == 0x80) {
    --i;
    ++back;
  }
  if (i == 0) return;
  const unsigned char lead = static_cast<unsigned char>(s[i - 1]);
  size_t need = 1;
  if ((lead & 0xE0) == 0xC0) need = 2;
  else if ((lead & 0xF0) == 0xE0) need = 3;
  else if ((lead & 0xF8) == 0xF0) need = 4;
  if (lead >= 0x80 && back + 1 < need) s.resize(i - 1);
}
}  // namespace

TtsDemoActivity::TtsDemoActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("TtsDemo", renderer, mappedInput) {}

TtsDemoActivity::~TtsDemoActivity() = default;

std::unique_ptr<Activity> TtsDemoActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  auto* app = new (std::nothrow) TtsDemoActivity(renderer, mappedInput);
  if (!app) LOG_ERR("TTS", "OOM: activity");
  return std::unique_ptr<Activity>(app);
}

TtsDemoActivity::Rect TtsDemoActivity::contentArea() const {
  const ::Rect safe = UITheme::getContentArea(renderer);
  const int w = std::min(kMaxBaseW, safe.width);
  const int x = safe.x + std::max(0, (safe.width - w) / 2);
  return {x, safe.y, w, safe.height};
}

void TtsDemoActivity::onEnter() {
  Activity::onEnter();
  savedOrientation_ = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Portrait);
  toybox::ensureFonts(renderer);
  view_ = View::Main;
  note_ = "";
  fullRefresh_ = true;

  auto& out = audio::Output::get();
  if (out.route() == audio::OutputRoute::LeAudio) {
    out.leStart();
    leaudio::playerScreen(true);
  }
  EspeakTts::instance().begin();
  seenTtsChanges_ = EspeakTts::instance().changes();
  seenVolume_ = out.volume();
  seenUsbState_ = out.usbState();
  seenUsbStarted_ = out.usbHostStarted();
  if (audio::LeLink* link = audio::defaultLeLink()) {
    audio::LeLinkStatus ls;
    link->status(ls);
    seenLinkVersion_ = ls.version;
  }
  requestUpdate();
}

void TtsDemoActivity::onExit() {
  leaudio::playerScreen(false);
  EspeakTts::instance().end();
  if (!audio::Output::supportsWiredUsb() || audio::Output::get().route() == audio::OutputRoute::LeAudio) {
    leaudio::off();
  }
  renderer.setOrientation(savedOrientation_);
  Activity::onExit();
}

bool TtsDemoActivity::skipLoopDelay() {
  const auto s = EspeakTts::instance().state();
  return s == EspeakTts::State::Speaking || s == EspeakTts::State::Loading || leaudio::busy();
}

bool TtsDemoActivity::preventAutoSleep() { return skipLoopDelay() || audio::Output::get().isStreaming(); }

TtsDemoActivity::Rect TtsDemoActivity::button(int id) const {
  const Rect a = contentArea();
  const int wide = a.w - 2 * kMargin;
  const int x0 = a.x + kMargin;
  const int y0 = a.y;
  const int btnW1 = (wide - 20) * 38 / 100;
  const int btnW2 = (wide - 20) * 32 / 100;
  const int btnW3 = wide - 20 - btnW1 - btnW2;

  switch (id) {
    case SwitchRoute:
      return audio::Output::supportsWiredUsb() ? Rect{a.x + a.w - kMargin - 118, y0 + 70, 108, 34} : Rect{0, 0, 0, 0};
    case ChooseDev:
      return {x0, y0 + 152, btnW1, 46};
    case ConnAction:
      return {x0 + btnW1 + 10, y0 + 152, btnW2, 46};
    case ForgetDev:
      return {x0 + btnW1 + btnW2 + 20, y0 + 152, btnW3, 46};
    case SayVi:
      return {x0, y0 + 216, wide, 58};
    case SayEn:
      return {x0, y0 + 284, wide, 58};
    case SayFile:
      return {x0, y0 + 352, wide, 58};
    case Stop:
      return {x0, y0 + 420, wide, 52};
    case VolDown:
      return {x0, y0 + 484, 96, 54};
    case VolUp:
      return {a.x + a.w - kMargin - 96, y0 + 484, 96, 54};
    case RateDown:
      return {x0, y0 + 548, 96, 54};
    case RateUp:
      return {a.x + a.w - kMargin - 96, y0 + 548, 96, 54};
    default:
      return {0, 0, 0, 0};
  }
}

TtsDemoActivity::Rect TtsDemoActivity::deviceRowRect(int index) const {
  const Rect a = contentArea();
  return {a.x + kMargin, a.y + 112 + index * 66, a.w - 2 * kMargin, 56};
}

TtsDemoActivity::Rect TtsDemoActivity::searchAgainRect() const {
  const Rect a = contentArea();
  return {a.x + kMargin, a.y + a.h - 72, a.w - 2 * kMargin, 56};
}

void TtsDemoActivity::leave() {
  leaudio::playerScreen(false);
  EspeakTts::instance().end();
  if (!audio::Output::supportsWiredUsb() || audio::Output::get().route() == audio::OutputRoute::LeAudio) {
    leaudio::off();
  }
  shelf::leave(renderer, mappedInput);
}

void TtsDemoActivity::openDevices() {
  view_ = View::Devices;
  sawDiscovering_ = false;
  searched_ = false;
  discoverStartedAt_ = millis();
  lastScanRepaintMs_ = millis();
  if (audio::LeLink* link = audio::defaultLeLink()) link->discover();
  refreshDevices();
  discovering_ = true;
  fullRefresh_ = true;
  requestUpdate();
}

void TtsDemoActivity::refreshDevices() {
  audio::LeLink* link = audio::defaultLeLink();
  if (!link) {
    deviceCount_ = 0;
    discovering_ = false;
    return;
  }
  audio::LeLinkStatus ls;
  link->status(ls);
  discovering_ = ls.discovering;
  deviceCount_ = link->devices(devices_, kMaxDevices);
}

void TtsDemoActivity::sayFile() {
  HalFile file;
  if (!Storage.openFileForRead("TTS", kFilePath, file)) {
    note_ = "Không thấy /tts.txt trên thẻ nhớ";
    return;
  }
  std::string text;
  text.resize(kMaxFileBytes);
  const int got = file.read(text.data(), kMaxFileBytes);
  file.close();
  if (got <= 0) {
    note_ = "/tts.txt trống";
    return;
  }
  text.resize(static_cast<size_t>(got));
  trimUtf8Tail(text);
  if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
      static_cast<unsigned char>(text[2]) == 0xBF) {
    text.erase(0, 3);
  }
  char buf[64];
  std::snprintf(buf, sizeof(buf), "Đọc /tts.txt (%u byte)", static_cast<unsigned>(text.size()));
  note_ = buf;
  EspeakTts::instance().say(text, "vi");
}

void TtsDemoActivity::press(int id) {
  auto& tts = EspeakTts::instance();
  auto& out = audio::Output::get();
  const bool usbRoute = audio::Output::supportsWiredUsb() && out.route() == audio::OutputRoute::Usb;
  audio::LeLink* link = audio::defaultLeLink();
  audio::LeLinkStatus ls;
  if (link) link->status(ls);

  switch (id) {
    case SwitchRoute: {
      if (!audio::Output::supportsWiredUsb()) return;
      const auto next = usbRoute ? audio::OutputRoute::LeAudio : audio::OutputRoute::Usb;
      if (!out.setRoute(next)) {
        note_ = "Cần khởi động lại máy để đổi USB <-> BLE";
        requestUpdate();
        return;
      }
      if (next == audio::OutputRoute::LeAudio) {
        out.leStart();
        leaudio::playerScreen(true);
        note_ = "Đã chuyển sang Bluetooth LE Audio";
      } else {
        leaudio::playerScreen(false);
        note_ = "Đã chuyển sang tai nghe USB-C";
      }
      break;
    }
    case ChooseDev:
      if (usbRoute) {
        if (out.usbStart()) {
          note_ = "USB Host đã bật, hãy cắm tai nghe USB-C";
        } else {
          const char* err = out.usbLastError();
          note_ = (err && err[0]) ? err : "Không bật được USB Host";
        }
        break;
      }
      openDevices();
      return;
    case ConnAction: {
      if (usbRoute) {
        press(SwitchRoute);
        return;
      }
      if (!link || ls.wifi) return;
      const auto line = audio::leStatusLine(ls);
      const auto act = audio::leRowAction(line);
      if (act == audio::LeRowAction::Connect) {
        if (!ls.saved) {
          openDevices();
          return;
        }
        leaudio::connectAndPair();
      } else {
        leaudio::off();
      }
      break;
    }
    case ForgetDev:
      if (!usbRoute && link && ls.saved && !ls.wifi) link->forget();
      break;
    case SayVi:
      note_ = "Đọc mẫu tiếng Việt...";
      tts.say(kSampleVi, "vi");
      break;
    case SayEn:
      note_ = "Đọc mẫu tiếng Anh...";
      tts.say(kSampleEn, "en");
      break;
    case SayFile:
      sayFile();
      break;
    case Stop:
      note_ = "Đã dừng";
      tts.stop();
      break;
    case VolDown:
      out.setVolume(out.volume() - 10);
      break;
    case VolUp:
      out.setVolume(out.volume() + 10);
      break;
    case RateDown:
      tts.setRate(std::max(80, tts.rate() - 20));
      break;
    case RateUp:
      tts.setRate(std::min(300, tts.rate() + 20));
      break;
    default:
      return;
  }
  requestUpdate();
}

void TtsDemoActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (view_ == View::Devices) {
      view_ = View::Main;
      fullRefresh_ = true;
      requestUpdate();
    } else {
      leave();
    }
    return;
  }

  if (view_ == View::Main && mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    press(SayVi);
    return;
  }

  const unsigned long now = millis();
  if (now - lastPollMs_ >= 250) {
    lastPollMs_ = now;
    bool needDraw = false;

    const uint32_t ttsChanges = EspeakTts::instance().changes();
    if (ttsChanges != seenTtsChanges_) {
      seenTtsChanges_ = ttsChanges;
      const std::string n = EspeakTts::instance().lastNote();
      if (!n.empty()) note_ = n;
      needDraw = true;
    }

    auto& out = audio::Output::get();
    const int vol = out.volume();
    if (vol != seenVolume_) {
      seenVolume_ = vol;
      needDraw = true;
    }

    if (audio::Output::supportsWiredUsb()) {
      const auto usbSt = out.usbState();
      const bool usbOn = out.usbHostStarted();
      if (usbSt != seenUsbState_ || usbOn != seenUsbStarted_) {
        seenUsbState_ = usbSt;
        seenUsbStarted_ = usbOn;
        needDraw = true;
      }
    }

    if (audio::LeLink* link = audio::defaultLeLink()) {
      audio::LeLinkStatus ls;
      link->status(ls);
      if (ls.version != seenLinkVersion_) {
        seenLinkVersion_ = ls.version;
        needDraw = true;
      }
      if (view_ == View::Devices) {
        const bool prevSearching = discovering_;
        const bool prevSearched = searched_;
        const int prevCount = deviceCount_;
        refreshDevices();
        if (discovering_) sawDiscovering_ = true;
        if (!searched_ && ((sawDiscovering_ && !discovering_) || now - discoverStartedAt_ > 12000)) searched_ = true;
        if (!searched_ && !sawDiscovering_) discovering_ = true;
        if (searched_ != prevSearched || (!discovering_ && prevSearching)) {
          needDraw = true;
        } else if ((deviceCount_ != prevCount || discovering_ != prevSearching) && now - lastScanRepaintMs_ >= 2000) {
          lastScanRepaintMs_ = now;
          needDraw = true;
        }
      }
    }

    if (needDraw) requestUpdate();
  }

  int tx = 0, ty = 0;
  if (!mappedInput.wasScreenTapped(tx, ty)) return;
  const Rect area = contentArea();
  if (inRect(tx, ty, 0, 0, area.x + 110, area.y + 64)) {
    if (view_ == View::Devices) {
      view_ = View::Main;
      fullRefresh_ = true;
      requestUpdate();
    } else {
      leave();
    }
    return;
  }

  if (view_ == View::Devices) {
    audio::LeLink* link = audio::defaultLeLink();
    for (int i = 0; i < deviceCount_ && i < kMaxDevices; ++i) {
      const Rect r = deviceRowRect(i);
      if (inRect(tx, ty, r.x, r.y, r.w, r.h)) {
        if (link) link->choose(i);
        view_ = View::Main;
        fullRefresh_ = true;
        requestUpdate();
        return;
      }
    }
    const Rect sr = searchAgainRect();
    if (inRect(tx, ty, sr.x, sr.y, sr.w, sr.h)) {
      openDevices();
      return;
    }
    return;
  }

  for (int id = 0; id < Count; ++id) {
    const Rect r = button(id);
    if (r.w > 0 && inRect(tx, ty, r.x, r.y, r.w, r.h)) {
      press(id);
      return;
    }
  }
}

void TtsDemoActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const Rect a = contentArea();

  if (view_ == View::Devices) {
    pixelui::drawHeader(renderer, "Chọn tai nghe LE Audio", true);
    const char* sub = discovering_ ? "Đang quét thiết bị LE Audio gần đây..."
                      : deviceCount_ == 0 ? "Không thấy tai nghe LE Audio (hãy bật chế độ ghép đôi)."
                                          : "Chạm để chọn và ghép đôi:";
    renderer.drawText(UI_10_FONT_ID, a.x + kMargin, a.y + 74, sub, true);

    for (int i = 0; i < deviceCount_ && i < kMaxDevices; ++i) {
      const Rect r = deviceRowRect(i);
      const auto& d = devices_[i];
      if (d.chosen) {
        renderer.fillRoundedRect(r.x, r.y, r.w, r.h, 10, Black);
      } else {
        renderer.drawRoundedRect(r.x, r.y, r.w, r.h, 2, 10, true);
      }
      const char* tag = d.chosen ? "Đã chọn" : d.saved ? "Đã lưu" : d.pair ? "Tai nghe đôi" : "";
      const char* name = d.name[0] ? d.name : "(Không tên)";
      renderer.drawText(UI_12_FONT_ID, r.x + 14, r.y + 12, name, !d.chosen);
      if (tag[0]) {
        const int tw = renderer.getTextWidth(UI_10_FONT_ID, tag);
        renderer.drawText(UI_10_FONT_ID, r.x + r.w - tw - 14, r.y + 16, tag, !d.chosen);
      }
    }

    const Rect sr = searchAgainRect();
    renderer.drawRoundedRect(sr.x, sr.y, sr.w, sr.h, 2, 12, true);
    const char* sl = discovering_ ? "Đang tìm..." : "Tìm lại";
    const int tw = renderer.getTextWidth(UI_12_FONT_ID, sl);
    const int th = renderer.getLineHeight(UI_12_FONT_ID);
    renderer.drawText(UI_12_FONT_ID, sr.x + (sr.w - tw) / 2, sr.y + (sr.h - th) / 2, sl, true);

    if (fullRefresh_) {
      fullRefresh_ = false;
      renderer.displayBuffer(HalDisplay::FULL_REFRESH);
    } else {
      renderer.displayBuffer(HalDisplay::FAST_REFRESH);
    }
    return;
  }

  auto& tts = EspeakTts::instance();
  auto& out = audio::Output::get();
  const auto state = tts.state();
  const bool hasUsb = audio::Output::supportsWiredUsb();
  const bool usbRoute = hasUsb && out.route() == audio::OutputRoute::Usb;

  pixelui::drawHeader(renderer, hasUsb ? "TTS · USB-C / BLE" : "TTS · Bluetooth LE", true);

  // Audio output status card
  renderer.drawRoundedRect(a.x + kMargin, a.y + 64, a.w - 2 * kMargin, 142, 2, 12, true);
  char line[128];

  if (hasUsb) {
    const Rect sr = button(SwitchRoute);
    renderer.drawRoundedRect(sr.x, sr.y, sr.w, sr.h, 1, 8, true);
    const char* swLabel = usbRoute ? "-> BT LE" : "-> USB-C";
    const int swTw = renderer.getTextWidth(UI_10_FONT_ID, swLabel);
    const int swTh = renderer.getLineHeight(UI_10_FONT_ID);
    renderer.drawText(UI_10_FONT_ID, sr.x + (sr.w - swTw) / 2, sr.y + (sr.h - swTh) / 2, swLabel, true);
  }

  if (usbRoute) {
    char prod[40] = {};
    out.usbProduct(prod, sizeof(prod));
    const auto ust = out.usbState();
    std::snprintf(line, sizeof(line), "USB-C: %s",
                  ust == audio::OutputState::Ready ? (prod[0] ? prod : "Đã nhận DAC")
                  : out.usbHostStarted()           ? "Đang chờ cắm tai nghe..."
                                                   : "Chưa bật USB Host");
    renderer.drawText(UI_12_FONT_ID, a.x + kMargin + 12, a.y + 74, line, true);

    if (ust == audio::OutputState::Ready) {
      std::snprintf(line, sizeof(line), "Sẵn sàng · %lu Hz (UAC)", static_cast<unsigned long>(out.streamSampleRate()));
    } else if (ust == audio::OutputState::Failed && out.usbLastError()[0]) {
      std::snprintf(line, sizeof(line), "%s", out.usbLastError());
    } else if (out.usbHostStarted()) {
      std::snprintf(line, sizeof(line), "Cắm tai nghe Type-C có chip DAC");
    } else {
      std::snprintf(line, sizeof(line), "Bấm Bật USB-C hoặc Đọc để khởi động");
    }
    renderer.drawText(UI_10_FONT_ID, a.x + kMargin + 12, a.y + 110, line, true);

    const char* usbLabels[3] = {out.usbHostStarted() ? "USB Bật" : "Bật USB-C", "Dùng BLE", "-"};
    for (int id = ChooseDev; id <= ForgetDev; ++id) {
      const Rect r = button(id);
      renderer.drawRoundedRect(r.x, r.y, r.w, r.h, 1, 10, true);
      const char* lbl = usbLabels[id - ChooseDev];
      const int tw = renderer.getTextWidth(UI_10_FONT_ID, lbl);
      const int th = renderer.getLineHeight(UI_10_FONT_ID);
      renderer.drawText(UI_10_FONT_ID, r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2, lbl, true);
    }
  } else {
    audio::LeLinkStatus ls;
    if (audio::LeLink* link = audio::defaultLeLink()) link->status(ls);
    const auto leLine = audio::leStatusLine(ls);
    const auto leAct = audio::leRowAction(leLine);

    std::snprintf(line, sizeof(line), "Tai nghe: %s", ls.name[0] ? ls.name : "Chưa chọn");
    renderer.drawText(UI_12_FONT_ID, a.x + kMargin + 12, a.y + 74, line, true);

    const char* reason = "";
    if (ls.refusal != audio::LeRefusal::None) {
      reason = leRefusalText(ls.refusal);
    } else {
      reason = audio::leStatusReason(ls, leLine);
    }
    if (reason && reason[0]) {
      std::snprintf(line, sizeof(line), "%s · %s", leLineText(leLine), reason);
    } else if (!ls.single && (leLine == audio::LeLine::Connected || leLine == audio::LeLine::ConnectedLeft ||
                              leLine == audio::LeLine::ConnectedRight)) {
      const bool lUp = audio::leLinePresent(ls.bud[audio::leLeftLane(ls)].state);
      const bool rUp = audio::leLinePresent(ls.bud[audio::leRightLane(ls)].state);
      std::snprintf(line, sizeof(line), "%s (L:%s R:%s)", leLineText(leLine), lUp ? "OK" : "-", rUp ? "OK" : "-");
    } else {
      std::snprintf(line, sizeof(line), "%s", leLineText(leLine));
    }
    renderer.drawText(UI_10_FONT_ID, a.x + kMargin + 12, a.y + 110, line, true);

    const char* cardLabels[3] = {"Chọn tai nghe", !ls.saved && leAct == audio::LeRowAction::Connect ? "Tìm" : leActionLabel(leAct),
                                 "Quên"};
    for (int id = ChooseDev; id <= ForgetDev; ++id) {
      const Rect r = button(id);
      const bool disabled = (id == ForgetDev && (!ls.saved || ls.wifi)) || (id == ConnAction && ls.wifi);
      renderer.drawRoundedRect(r.x, r.y, r.w, r.h, 1, 10, true);
      const char* lbl = disabled ? "-" : cardLabels[id - ChooseDev];
      const int tw = renderer.getTextWidth(UI_10_FONT_ID, lbl);
      const int th = renderer.getLineHeight(UI_10_FONT_ID);
      renderer.drawText(UI_10_FONT_ID, r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2, lbl, true);
    }
  }

  // TTS action buttons
  const char* btnLabels[Count] = {"", "", "", "", "Đọc câu tiếng Việt", "Read English sample", "Đọc file /tts.txt", "Dừng",
                                  "-", "+", "-", "+"};
  for (int id = SayVi; id < Count; ++id) {
    const Rect r = button(id);
    const bool primary = (id == SayVi);
    if (primary) {
      renderer.fillRoundedRect(r.x, r.y, r.w, r.h, 12, Black);
    } else {
      renderer.drawRoundedRect(r.x, r.y, r.w, r.h, 2, 12, true);
    }
    const int tw = renderer.getTextWidth(UI_12_FONT_ID, btnLabels[id]);
    const int th = renderer.getLineHeight(UI_12_FONT_ID);
    renderer.drawText(UI_12_FONT_ID, r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2, btnLabels[id], !primary);
  }

  const int th = renderer.getLineHeight(UI_12_FONT_ID);
  std::snprintf(line, sizeof(line), "Âm lượng %d%%", out.volume());
  int tw = renderer.getTextWidth(UI_12_FONT_ID, line);
  renderer.drawText(UI_12_FONT_ID, a.x + (a.w - tw) / 2, a.y + 484 + (54 - th) / 2, line, true);

  std::snprintf(line, sizeof(line), "Tốc độ %d từ/phút", tts.rate());
  tw = renderer.getTextWidth(UI_12_FONT_ID, line);
  renderer.drawText(UI_12_FONT_ID, a.x + (a.w - tw) / 2, a.y + 548 + (54 - th) / 2, line, true);

  // Footer
  std::snprintf(line, sizeof(line), "eSpeak: %s", ttsStateText(state));
  renderer.drawText(UI_10_FONT_ID, a.x + kMargin, a.y + 616, line, true);
  const char* foot = (state == EspeakTts::State::Failed) ? tts.lastError()
                     : !note_.empty()                    ? note_.c_str()
                                                         : "Chép /tts.txt (UTF-8) vào thẻ nhớ để đọc.";
  renderer.drawText(UI_10_FONT_ID, a.x + kMargin, a.y + 644, foot, true);
  renderer.drawText(UI_10_FONT_ID, a.x + kMargin, a.y + 672,
                    hasUsb ? "Hỗ trợ tai nghe USB-C (DAC UAC) & Bluetooth LE Audio."
                           : "Chỉ hỗ trợ tai nghe Bluetooth LE Audio (LC3 48kHz).",
                    true);

  if (fullRefresh_) {
    fullRefresh_ = false;
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}

#endif  // CROSSNEXT_TTS_LE
