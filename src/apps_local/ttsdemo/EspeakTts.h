#pragma once

// DEMO: eSpeak NG (GPLv3, pschatzmann/arduino-espeak-ng) on a worker task,
// with its 22.05 kHz mono output played through BuzzerPcm.
//
// The engine data (phoneme tables plus the Vietnamese and English
// dictionaries) is compiled into flash and served to eSpeak through a
// read-only "/mem" VFS. eSpeak's own heap goes to PSRAM.

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

namespace ttsdemo {

class EspeakTts {
 public:
  enum class State : uint8_t { Off, Loading, Ready, Speaking, Failed };

  static EspeakTts& instance();

  // Starts the worker; the engine loads on it (state Loading, then Ready).
  bool begin();
  // Stops speech, unloads the engine and ends the worker. Blocks briefly.
  void end();

  // Speaks `text` (UTF-8) with an eSpeak voice name ("vi", "en"); replaces
  // whatever is being spoken.
  void say(const std::string& text, const char* voice);
  void stop();

  State state() const { return state_.load(); }
  // Bumped on every state change, so a screen knows when to redraw.
  uint32_t changes() const { return changes_.load(); }
  const char* lastError() const { return error_; }

  // eSpeak speaking rate in words per minute (80..450).
  void setRate(int wpm) { rate_.store(wpm); }
  int rate() const { return rate_.load(); }

 private:
  struct Request {
    std::string text;
    std::string voice;
  };

  static void taskEntry(void* self);
  void taskMain();
  bool initEngine();
  void speak(const Request& request);
  void setState(State s);

  void* task_ = nullptr;
  std::atomic<State> state_{State::Off};
  std::atomic<uint32_t> changes_{0};
  std::atomic<bool> abort_{false};
  std::atomic<bool> quit_{false};
  std::atomic<bool> done_{true};
  std::atomic<int> rate_{150};
  std::mutex mutex_;
  std::unique_ptr<Request> pending_;
  std::string currentVoice_;
  const char* error_ = "";
};

}  // namespace ttsdemo
