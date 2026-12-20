#if CROSSNEXT_TTS_DEMO
#include "EspeakTts.h"

#include <Arduino.h>
#include <Logging.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <cstring>

#include "BuzzerPcm.h"

// eSpeak NG and its data. Kept last and in this one translation unit: its
// config header defines a pile of HAVE_* macros, and each data header defines
// (not declares) its array and length.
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

namespace ttsdemo {
namespace {

constexpr uint32_t kTaskStack = 12 * 1024;
constexpr size_t kMaxChunk = 400;  // bytes of text per espeak_Synth call

// The read-only "/mem" file system eSpeak reads its data from. Registered with
// the VFS once and kept: it must live in static storage (its esp_vfs_t has to
// start zeroed) and the VFS keeps a pointer to it.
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

// eSpeak's audio output: little-endian 16-bit mono bytes, in pieces of any
// length (an odd byte can be left over between calls).
class PcmSink final : public Print {
 public:
  explicit PcmSink(const std::atomic<bool>& abort) : abort_(abort) {}

  size_t write(uint8_t b) override { return write(&b, 1); }

  size_t write(const uint8_t* buf, size_t n) override {
    if (abort_.load(std::memory_order_relaxed)) return n;  // discard: speech was stopped
    size_t i = 0;
    if (haveOdd_ && n > 0) {
      const int16_t s = static_cast<int16_t>(odd_ | (uint16_t(buf[0]) << 8));
      BuzzerPcm::instance().write(&s, 1, abort_);
      haveOdd_ = false;
      i = 1;
    }
    int16_t block[128];
    while (n - i >= 2) {
      const size_t samples = std::min<size_t>((n - i) / 2, sizeof(block) / sizeof(block[0]));
      std::memcpy(block, buf + i, samples * 2);
      BuzzerPcm::instance().write(block, samples, abort_);
      i += samples * 2;
    }
    if (i < n) {
      odd_ = buf[i];
      haveOdd_ = true;
    }
    return n;
  }

  void reset() { haveOdd_ = false; }

 private:
  const std::atomic<bool>& abort_;
  uint8_t odd_ = 0;
  bool haveOdd_ = false;
};

PcmSink* g_sink = nullptr;

bool endsSentence(char c) { return c == '.' || c == '!' || c == '?' || c == ';' || c == ':' || c == '\n'; }

}  // namespace

EspeakTts& EspeakTts::instance() {
  static EspeakTts tts;
  return tts;
}

void EspeakTts::setState(State s) {
  state_.store(s);
  changes_.fetch_add(1);
}

bool EspeakTts::begin() {
  if (task_) return true;
  quit_ = false;
  abort_ = false;
  done_ = false;
  setState(State::Loading);
  TaskHandle_t handle = nullptr;
  if (xTaskCreatePinnedToCore(&EspeakTts::taskEntry, "espeak", kTaskStack, this, 3, &handle, 0) != pdPASS) {
    error_ = "no memory for the speech task";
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
  if (!done_.load()) LOG_ERR("TTS", "speech task did not stop in 5 s");
  task_ = nullptr;
}

void EspeakTts::say(const std::string& text, const char* voice) {
  if (!task_) return;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    pending_.reset(new (std::nothrow) Request{text, voice ? voice : "vi"});
  }
  abort_ = true;  // interrupt what is playing; the worker clears it for the new request
  xTaskNotifyGive(static_cast<TaskHandle_t>(task_));
}

void EspeakTts::stop() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    pending_.reset();
  }
  abort_ = true;
}

void EspeakTts::taskEntry(void* self) { static_cast<EspeakTts*>(self)->taskMain(); }

bool EspeakTts::initEngine() {
  memoryFs();
  static PcmSink sink(abort_);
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
  espeak_SetParameter(espeakVOLUME, 160, 0);  // above 100 eSpeak compresses: louder on a weak buzzer
  if (!BuzzerPcm::instance().start(static_cast<uint32_t>(rate))) {
    error_ = "could not drive the buzzer";
    return false;
  }
  LOG_INF("TTS", "eSpeak ready: %d Hz in %lu ms; free internal %u, PSRAM %u", rate,
          static_cast<unsigned long>(millis() - t0), static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
          static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  return true;
}

void EspeakTts::speak(const Request& request) {
  setState(State::Speaking);
  auto& pcm = BuzzerPcm::instance();
  if (request.voice != currentVoice_) {
    if (espeak_SetVoiceByName(request.voice.c_str()) == EE_OK) {
      currentVoice_ = request.voice;
    } else {
      LOG_ERR("TTS", "voice %s not found", request.voice.c_str());
    }
  }
  espeak_SetParameter(espeakRATE, rate_.load(), 0);
  if (g_sink) g_sink->reset();
  pcm.ensureCarrier();
  pcm.rampUp();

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
    pcm.ensureCarrier();
    const espeak_ERROR rc = espeak_Synth(chunk.c_str(), chunk.size() + 1, 0, POS_CHARACTER, 0, espeakCHARS_UTF8,
                                         nullptr, nullptr);
    if (rc != EE_OK) LOG_ERR("TTS", "espeak_Synth error %d", static_cast<int>(rc));
  }
  if (abort_.load()) {
    pcm.clear();
  } else {
    pcm.rampDown(abort_);
  }
  LOG_INF("TTS", "spoke %u bytes in %lu ms (%lu underruns so far)%s", static_cast<unsigned>(text.size()),
          static_cast<unsigned long>(millis() - t0), static_cast<unsigned long>(pcm.underruns()),
          abort_.load() ? ", stopped" : "");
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
  BuzzerPcm::instance().stop();
  setState(State::Off);
  done_ = true;
  vTaskDelete(nullptr);
}

}  // namespace ttsdemo

#endif  // CROSSNEXT_TTS_DEMO
