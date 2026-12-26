#if CROSSNEXT_TTS_LE
#include "EspeakTts.h"

#include <Arduino.h>
#include <Logging.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <freertos/FreeRTOS.h>
#include <freertos/idf_additions.h>
#include <freertos/task.h>

#include <algorithm>
#include <cstring>

#include "audio/AudioOutput.h"
#include "audio/LeAudioLink.h"
#include "audio/LeStatusLine.h"

// eSpeak NG and its data. Kept last and in this one translation unit.
#include "config-espk.h"
#include "FileSystems.h"
#include "pcaudiolib/audio_object.h"
#include "speak_lib.h"
#include "data/en_dict.h"
#include "data/intonations.h"
#include "data/lang/aav/vi.h"
#include "data/lang/gmw/en.h"
#include "data/phondata.h"
#include "data/phonindex.h"
#include "data/phontab.h"
#include "data/vi_dict.h"

// arduino-espeak-ng's ReadPhFile() assigns flash .rodata pointers from
// espeak_mem_map() directly into phoneme_tab_data/phoneme_index/phondata_ptr/tunes,
// and FreePhData() inside espeak_Terminate() calls espeak_free() on them.
// On ESP32-S3, DROM and PSRAM share 0x3Cxxxxxx, so require !esp_ptr_external_ram()
// alongside esp_ptr_in_drom() so PSRAM heap allocations are still freed normally.
extern "C" void __real_espeak_free(void* ptr);
extern "C" void __wrap_espeak_free(void* ptr) {
  if (!ptr) return;
  if (esp_ptr_in_drom(ptr) && !esp_ptr_external_ram(ptr)) return;
  __real_espeak_free(ptr);
}

namespace ttsdemo {
namespace {

constexpr uint32_t kTaskStack = 12 * 1024;
constexpr size_t kMaxChunk = 400;

file_systems::FileSystemMemory& memoryFs() {
  static file_systems::FileSystemMemory fs("/mem");
  static bool filled = false;
  if (!filled) {
    fs.add("/mem/data/phontab", espeak_ng_data_phontab, espeak_ng_data_phontab_len);
    fs.add("/mem/data/phonindex", espeak_ng_data_phonindex, espeak_ng_data_phonindex_len);
    fs.add("/mem/data/phondata", espeak_ng_data_phondata, espeak_ng_data_phondata_len);
    fs.add("/mem/data/intonations", espeak_ng_data_intonations, espeak_ng_data_intonations_len);
    fs.add("/mem/data/vi_dict", espeak_ng_data_vi_dict, espeak_ng_data_vi_dict_len);
    fs.add("/mem/data/lang/vi", espeak_ng_data_lang_aav_vi, espeak_ng_data_lang_aav_vi_len);
    fs.add("/mem/data/en_dict", espeak_ng_data_en_dict, espeak_ng_data_en_dict_len);
    fs.add("/mem/data/lang/en", espeak_ng_data_lang_gmw_en, espeak_ng_data_lang_gmw_en_len);
    filled = true;
  }
  return fs;
}

// Receives 16-bit mono PCM from eSpeak (22050 Hz), linearly resamples to 48000 Hz stereo,
// and writes into audio::Output::get().
class LePcmSink final : public Print {
 public:
  explicit LePcmSink(const std::atomic<bool>& abort) : abort_(abort) {}

  void reset(const uint32_t inRate, const uint32_t outRate = 48000) {
    inRate_ = inRate ? inRate : 22050u;
    outRate_ = outRate ? outRate : 48000u;
    haveOdd_ = false;
    odd_ = 0;
    hasPrev_ = false;
    prev_ = 0;
    phase_ = 0;
    outFrames_ = 0;
  }

  size_t write(uint8_t b) override { return write(&b, 1); }

  size_t write(const uint8_t* buf, size_t n) override {
    if (abort_.load(std::memory_order_relaxed)) return n;
    size_t i = 0;
    if (haveOdd_ && n > 0) {
      const int16_t s = static_cast<int16_t>(odd_ | (uint16_t(buf[0]) << 8));
      pushMono(&s, 1);
      haveOdd_ = false;
      i = 1;
    }
    int16_t block[128];
    while (n - i >= 2) {
      if (abort_.load(std::memory_order_relaxed)) return n;
      const size_t samples = std::min<size_t>((n - i) / 2, sizeof(block) / sizeof(block[0]));
      std::memcpy(block, buf + i, samples * 2);
      pushMono(block, samples);
      i += samples * 2;
    }
    if (i < n) {
      odd_ = buf[i];
      haveOdd_ = true;
    }
    return n;
  }

  void finish() {
    if (outFrames_ > 0) {
      audio::Output::get().writeStereo(outBuf_, outFrames_, abort_);
      outFrames_ = 0;
    }
  }

 private:
  void pushMono(const int16_t* mono, const size_t count) {
    auto& out = audio::Output::get();
    for (size_t k = 0; k < count; ++k) {
      if (abort_.load(std::memory_order_relaxed)) return;
      const int16_t curr = mono[k];
      if (!hasPrev_) {
        prev_ = curr;
        hasPrev_ = true;
        emitSample(curr);
        continue;
      }
      // Emit outRate_ frames while interpolating between prev_ (at phase 0) and curr (at inRate_ step).
      while (phase_ < outRate_) {
        const int32_t interp =
            static_cast<int32_t>(prev_) + ((static_cast<int32_t>(curr) - prev_) * static_cast<int32_t>(phase_)) /
                                              static_cast<int32_t>(outRate_);
        emitSample(static_cast<int16_t>(interp));
        phase_ += inRate_;
      }
      phase_ -= outRate_;
      prev_ = curr;
    }
    if (outFrames_ > 0) {
      out.writeStereo(outBuf_, outFrames_, abort_);
      outFrames_ = 0;
    }
  }

  void emitSample(const int16_t s) {
    outBuf_[outFrames_ * 2] = s;
    outBuf_[outFrames_ * 2 + 1] = s;
    ++outFrames_;
    if (outFrames_ >= kOutChunk) {
      audio::Output::get().writeStereo(outBuf_, outFrames_, abort_);
      outFrames_ = 0;
    }
  }

  static constexpr size_t kOutChunk = 240;  // 5 ms at 48 kHz
  const std::atomic<bool>& abort_;
  uint32_t inRate_ = 22050;
  uint32_t outRate_ = 48000;
  bool haveOdd_ = false;
  uint8_t odd_ = 0;
  bool hasPrev_ = false;
  int16_t prev_ = 0;
  uint32_t phase_ = 0;
  int16_t outBuf_[kOutChunk * 2] = {};
  uint32_t outFrames_ = 0;
};

LePcmSink* g_sink = nullptr;

bool endsSentence(char c) { return c == '.' || c == '!' || c == '?' || c == '\n'; }

const char* connectFailureText(const audio::LeLinkStatus& ls) {
  if (ls.wifi) return "Hãy tắt Wi-Fi trước khi dùng Bluetooth LE";
  if (!ls.available) return ls.why[0] ? ls.why : "Bluetooth LE Audio không sẵn sàng";
  if (!ls.saved) return "Chưa chọn tai nghe LE Audio";
  switch (ls.refusal) {
    case audio::LeRefusal::NoLc3:
      return "Tai nghe không hỗ trợ codec LC3";
    case audio::LeRefusal::No48k:
      return "Tai nghe không hỗ trợ 48 kHz";
    case audio::LeRefusal::No10ms:
      return "Tai nghe không hỗ trợ khung 10 ms";
    case audio::LeRefusal::FrameSize:
      return "Kích thước khung LC3 không khớp";
    case audio::LeRefusal::Passkey:
      return "Không hỗ trợ tai nghe yêu cầu PIN";
    case audio::LeRefusal::NotPairable:
      return "Tai nghe chưa ở chế độ ghép đôi";
    case audio::LeRefusal::None:
      break;
  }
  for (const auto& b : ls.bud) {
    if (b.state == audio::LeBudState::Failed && b.detail[0]) return b.detail;
  }
  return ls.why[0] ? ls.why : "Không kết nối được tai nghe LE Audio";
}

}  // namespace

EspeakTts& EspeakTts::instance() {
  static EspeakTts tts;
  return tts;
}

void EspeakTts::setState(State s) {
  state_.store(s);
  changes_.fetch_add(1);
}

void EspeakTts::setNote(const std::string& n) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    note_ = n;
  }
  changes_.fetch_add(1);
}

std::string EspeakTts::lastNote() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return note_;
}

bool EspeakTts::begin() {
  if (task_) return true;
  quit_ = false;
  abort_ = false;
  done_ = false;
  speakFailed_ = false;
  setState(State::Loading);
  TaskHandle_t handle = nullptr;
  BaseType_t ok = xTaskCreatePinnedToCoreWithCaps(&EspeakTts::taskEntry, "espeak", kTaskStack, this, 3, &handle, 0,
                                                  MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  taskStackPsram_ = (ok == pdPASS);
  if (ok != pdPASS) {
    ok = xTaskCreatePinnedToCore(&EspeakTts::taskEntry, "espeak", kTaskStack, this, 3, &handle, 0);
  }
  if (ok != pdPASS) {
    error_ = "Không đủ bộ nhớ cho tác vụ đọc";
    done_ = true;
    setState(State::Failed);
    return false;
  }
  task_ = handle;
  return true;
}

void EspeakTts::end() {
  if (!task_) return;
  quit_ = true;
  abort_ = true;
  xTaskNotifyGive(static_cast<TaskHandle_t>(task_));
  const uint32_t start = millis();
  while (!done_.load() && millis() - start < 5000) delay(10);
  if (!done_.load()) {
    LOG_ERR("TTS", "speech task did not stop in 5 s");
    task_ = nullptr;
    return;
  }
  delay(20);
  TaskHandle_t handle = static_cast<TaskHandle_t>(task_);
  task_ = nullptr;
  if (taskStackPsram_)
    vTaskDeleteWithCaps(handle);
  else
    vTaskDelete(handle);
}

void EspeakTts::say(const std::string& text, const char* voice) {
  if (!task_) return;
  speakFailed_ = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    pending_.reset(new (std::nothrow) Request{text, voice ? voice : "vi"});
  }
  abort_ = true;
  xTaskNotifyGive(static_cast<TaskHandle_t>(task_));
}

void EspeakTts::stop() {
  speakFailed_ = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    pending_.reset();
  }
  abort_ = true;
}

void EspeakTts::taskEntry(void* self) { static_cast<EspeakTts*>(self)->taskMain(); }

bool EspeakTts::initEngine() {
  memoryFs();
  static LePcmSink sink(abort_);
  g_sink = &sink;
  espeak_set_audio_output(&sink);
  const uint32_t t0 = millis();
  const int rate = espeak_Initialize(AUDIO_OUTPUT_SYNCH_PLAYBACK, 500, "/mem/data", 0);
  if (rate <= 0) {
    error_ = "espeak_Initialize failed";
    return false;
  }
  if (espeak_SetVoiceByName("vi") != EE_OK) {
    error_ = "Vietnamese voice not found";
    return false;
  }
  currentVoice_ = "vi";
  sampleRate_ = static_cast<uint32_t>(rate);
  espeak_SetParameter(espeakVOLUME, 100, 0);
  sink.reset(sampleRate_);
  LOG_INF("TTS", "eSpeak ready: %d Hz in %lu ms; free internal %u, PSRAM %u", rate,
          static_cast<unsigned long>(millis() - t0),
          static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
          static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  return true;
}

void EspeakTts::speak(const Request& request) {
  setState(State::Speaking);
  speakFailed_ = false;
  auto& out = audio::Output::get();

  setNote(out.route() == audio::OutputRoute::Usb ? "Đang chờ tai nghe USB-C..." : "Đang mở luồng LE Audio...");
  if (!out.openAndStartStream(abort_, 15000)) {
    if (!abort_.load()) {
      speakFailed_ = true;
      if (out.route() == audio::OutputRoute::Usb) {
        const char* err = out.usbLastError();
        setNote((err && err[0]) ? err : "Không thấy tai nghe USB-C");
      } else {
        audio::LeLinkStatus ls;
        if (audio::LeLink* link = out.leLink()) link->status(ls);
        setNote(connectFailureText(ls));
      }
    }
    setState(State::Ready);
    return;
  }

  setNote(request.voice == "en" ? "Đang đọc tiếng Anh..." : "Đang đọc tiếng Việt...");
  if (request.voice != currentVoice_) {
    if (espeak_SetVoiceByName(request.voice.c_str()) == EE_OK) {
      currentVoice_ = request.voice;
    } else {
      LOG_ERR("TTS", "voice %s not found", request.voice.c_str());
    }
  }
  espeak_SetParameter(espeakRATE, rate_.load(), 0);
  if (g_sink) g_sink->reset(sampleRate_, out.streamSampleRate());

  const uint32_t t0 = millis();
  const std::string& text = request.text;
  size_t start = 0;
  std::string chunk;
  while (start < text.size() && !abort_.load()) {
    size_t end = start;
    size_t lastSpace = std::string::npos;
    while (end < text.size()) {
      const char c = text[end++];
      if (endsSentence(c)) break;
      if (c == ' ') lastSpace = end;
      if (end - start >= kMaxChunk && lastSpace != std::string::npos) {
        end = lastSpace;
        break;
      }
    }
    chunk.assign(text, start, end - start);
    start = end;
    if (chunk.find_first_not_of(" \t\r\n") == std::string::npos) continue;
    const espeak_ERROR rc =
        espeak_Synth(chunk.c_str(), chunk.size() + 1, 0, POS_CHARACTER, 0, espeakCHARS_UTF8, nullptr, nullptr);
    if (rc != EE_OK) LOG_ERR("TTS", "espeak_Synth error %d", static_cast<int>(rc));
  }
  if (abort_.load()) {
    out.flushAndStop();
    setNote("Đã dừng");
  } else {
    if (g_sink) g_sink->finish();
    out.drain(abort_);
    setNote("Đã đọc xong");
  }
  LOG_INF("TTS", "spoke %u bytes in %lu ms%s", static_cast<unsigned>(text.size()),
          static_cast<unsigned long>(millis() - t0), abort_.load() ? " (stopped)" : "");
  setState(State::Ready);
}

void EspeakTts::taskMain() {
  if (!initEngine()) {
    LOG_ERR("TTS", "%s", error_);
    setState(State::Failed);
    while (!quit_.load()) ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  } else {
    setState(State::Ready);
    while (!quit_.load()) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      if (quit_.load()) break;
      std::unique_ptr<Request> request;
      {
        std::lock_guard<std::mutex> lock(mutex_);
        request = std::move(pending_);
      }
      if (!request) continue;
      abort_ = false;
      speak(*request);
    }
    espeak_Terminate();
  }
  audio::Output::get().flushAndStop();
  setState(State::Off);
  done_ = true;
  vTaskSuspend(nullptr);
}

}  // namespace ttsdemo

#endif  // CROSSNEXT_TTS_LE
