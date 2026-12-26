#pragma once

// eSpeak NG (GPLv3, pschatzmann/arduino-espeak-ng) on a worker task,
// resampled from 22.05 kHz mono to 48 kHz stereo and streamed over Bluetooth LE Audio.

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

  bool begin();
  void end();

  void say(const std::string& text, const char* voice);
  void stop();

  State state() const { return state_.load(); }
  uint32_t changes() const { return changes_.load(); }
  bool lastSpeakFailed() const { return speakFailed_.load(); }
  const char* lastError() const { return error_; }
  std::string lastNote() const;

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
  void setNote(const std::string& n);

  void* task_ = nullptr;
  bool taskStackPsram_ = false;
  uint32_t sampleRate_ = 22050;
  std::atomic<State> state_{State::Off};
  std::atomic<uint32_t> changes_{0};
  std::atomic<bool> abort_{false};
  std::atomic<bool> quit_{false};
  std::atomic<bool> done_{true};
  std::atomic<bool> speakFailed_{false};
  std::atomic<int> rate_{150};
  mutable std::mutex mutex_;
  std::unique_ptr<Request> pending_;
  std::string currentVoice_;
  std::string note_;
  const char* error_ = "";
};

}  // namespace ttsdemo
