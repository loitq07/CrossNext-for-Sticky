#if CROSSNEXT_TTS_DEMO
#include "TtsDemoActivity.h"

#include <Arduino.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <new>

#include "../../MappedInputManager.h"
#include "../../fontIds.h"
#include "../Shelf.h"
#include "../ui/PixelMenuTheme.h"
#include "BuzzerPcm.h"
#include "EspeakTts.h"

namespace {
using ttsdemo::BuzzerPcm;
using ttsdemo::EspeakTts;

constexpr int kW = 480;
constexpr int kMargin = 20;
constexpr size_t kMaxFileBytes = 4000;
constexpr const char* kFilePath = "/tts.txt";

const char* const kSampleVi =
    "Xin chào. Đây là bản thử đọc văn bản bằng eSpeak, phát qua còi báo nhỏ của máy Sticky. "
    "Một, hai, ba, bốn, năm.";
const char* const kSampleEn =
    "Hello! This is a text to speech demo, playing through the little buzzer inside the Sticky. "
    "One, two, three, four, five.";

bool inRect(int px, int py, int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }

const char* stateText(EspeakTts::State s) {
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

// Drops a UTF-8 sequence cut off at the end of a buffer.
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

void TtsDemoActivity::onEnter() {
  Activity::onEnter();
  savedOrientation_ = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Portrait);
  toybox::ensureFonts(renderer);
  note_ = "";
  fullRefresh_ = true;
  EspeakTts::instance().begin();
  seenChanges_ = EspeakTts::instance().changes();
  requestUpdate();
}

void TtsDemoActivity::onExit() {
  EspeakTts::instance().end();
  renderer.setOrientation(savedOrientation_);
  Activity::onExit();
}

bool TtsDemoActivity::skipLoopDelay() {
  const auto s = EspeakTts::instance().state();
  return s == EspeakTts::State::Speaking || s == EspeakTts::State::Loading;
}

bool TtsDemoActivity::preventAutoSleep() { return skipLoopDelay(); }

TtsDemoActivity::Rect TtsDemoActivity::button(int id) const {
  constexpr int kWide = kW - 2 * kMargin;
  constexpr int kTall = 70;
  switch (id) {
    case SayVi:
      return {kMargin, 160, kWide, kTall};
    case SayEn:
      return {kMargin, 245, kWide, kTall};
    case SayFile:
      return {kMargin, 330, kWide, kTall};
    case Stop:
      return {kMargin, 415, kWide, kTall};
    case VolDown:
      return {kMargin, 520, 100, kTall};
    case VolUp:
      return {kW - kMargin - 100, 520, 100, kTall};
    case RateDown:
      return {kMargin, 610, 100, kTall};
    case RateUp:
      return {kW - kMargin - 100, 610, 100, kTall};
    default:
      return {0, 0, 0, 0};
  }
}

void TtsDemoActivity::leave() {
  EspeakTts::instance().end();
  shelf::leave(renderer, mappedInput);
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
  // A UTF-8 BOM would be read out as a stray symbol.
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
  auto& pcm = BuzzerPcm::instance();
  switch (id) {
    case SayVi:
      note_ = "Câu mẫu tiếng Việt";
      tts.say(kSampleVi, "vi");
      break;
    case SayEn:
      note_ = "English sample";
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
      pcm.setVolume(pcm.volume() - 1);
      break;
    case VolUp:
      pcm.setVolume(pcm.volume() + 1);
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
    leave();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    press(SayVi);
    return;
  }
  const uint32_t changes = EspeakTts::instance().changes();
  if (changes != seenChanges_) {
    seenChanges_ = changes;
    requestUpdate();
  }
  int tx = 0, ty = 0;
  if (!mappedInput.wasScreenTapped(tx, ty)) return;
  if (inRect(tx, ty, 0, 0, 100, 64)) {
    leave();
    return;
  }
  for (int id = 0; id < Count; ++id) {
    const Rect r = button(id);
    if (inRect(tx, ty, r.x, r.y, r.w, r.h)) {
      press(id);
      return;
    }
  }
}

void TtsDemoActivity::render(RenderLock&&) {
  auto& tts = EspeakTts::instance();
  const auto state = tts.state();
  const bool ready = state == EspeakTts::State::Ready || state == EspeakTts::State::Speaking;
  renderer.clearScreen();
  pixelui::drawHeader(renderer, "TTS demo (eSpeak)", true);

  char line[96];
  std::snprintf(line, sizeof(line), "Trạng thái: %s", stateText(state));
  renderer.drawText(UI_12_FONT_ID, kMargin, 78, line, true);
  if (state == EspeakTts::State::Failed) {
    renderer.drawText(UI_10_FONT_ID, kMargin, 112, tts.lastError(), true);
  } else if (!note_.empty()) {
    renderer.drawText(UI_10_FONT_ID, kMargin, 112, note_.c_str(), true);
  }

  const char* labels[Count] = {"Đọc câu tiếng Việt", "Read English sample", "Đọc file /tts.txt", "Dừng", "-", "+", "-",
                               "+"};
  for (int id = 0; id < Count; ++id) {
    const Rect r = button(id);
    const bool primary = id == SayVi;
    if (primary) {
      renderer.fillRoundedRect(r.x, r.y, r.w, r.h, 12, Black);
    } else {
      renderer.drawRoundedRect(r.x, r.y, r.w, r.h, 2, 12, true);
    }
    const int tw = renderer.getTextWidth(UI_12_FONT_ID, labels[id]);
    const int th = renderer.getLineHeight(UI_12_FONT_ID);
    renderer.drawText(UI_12_FONT_ID, r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2, labels[id], !primary);
  }

  std::snprintf(line, sizeof(line), "Âm lượng %d/%d", BuzzerPcm::instance().volume(), BuzzerPcm::kMaxVolume);
  int tw = renderer.getTextWidth(UI_12_FONT_ID, line);
  const int th = renderer.getLineHeight(UI_12_FONT_ID);
  renderer.drawText(UI_12_FONT_ID, (kW - tw) / 2, 520 + (70 - th) / 2, line, true);
  std::snprintf(line, sizeof(line), "Tốc độ %d từ/phút", tts.rate());
  tw = renderer.getTextWidth(UI_12_FONT_ID, line);
  renderer.drawText(UI_12_FONT_ID, (kW - tw) / 2, 610 + (70 - th) / 2, line, true);

  renderer.drawText(UI_10_FONT_ID, kMargin, 712, "Văn bản riêng: chép /tts.txt (UTF-8) vào thẻ.", true);
  renderer.drawText(UI_10_FONT_ID, kMargin, 742,
                    ready ? "Còi báo chỉ kêu rõ ở vài kHz: giọng sẽ rè, nhỏ." : "Lần đầu mở mất vài giây.", true);

  if (fullRefresh_) {
    fullRefresh_ = false;
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}

#endif  // CROSSNEXT_TTS_DEMO
