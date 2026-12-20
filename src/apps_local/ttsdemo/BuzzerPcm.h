#pragma once

// DEMO: 16-bit PCM through the Sticky's passive buzzer.
//
// The buzzer pin's LEDC channel is switched to a 78.125 kHz, 10-bit PWM
// carrier (80 MHz APB / 1024), far above hearing, and a general-purpose timer
// interrupt sets the duty cycle once per audio sample. The buzzer coil and its
// diaphragm average the carrier away, leaving the audio. A piezo/magnetic
// buzzer has one loud resonance (a few kHz) and almost no low end, so this is
// a curiosity, not a speaker: speech comes out thin and quiet.
//
// One producer task calls write(); the ISR is the only consumer.

#include <atomic>
#include <cstddef>
#include <cstdint>

struct gptimer_t;

namespace ttsdemo {

class BuzzerPcm {
 public:
  static BuzzerPcm& instance();

  // Takes the buzzer pin over at this sample rate. Idempotent.
  bool start(uint32_t sampleRate);
  // Silences the buzzer and gives the pin back to ordinary beeps.
  void stop();
  bool running() const { return running_; }

  // Queues samples, blocking while the ring is full. Returns early (dropping
  // the rest) once `abort` is set.
  void write(const int16_t* samples, size_t count, const std::atomic<bool>& abort);
  // Waits until everything queued has played (or abort is set).
  void drain(const std::atomic<bool>& abort);
  // Drops everything queued.
  void clear();
  // Ramps the output from silence to the mid level (or back) to avoid clicks.
  void rampUp();
  void rampDown(const std::atomic<bool>& abort);

  // 0..kMaxVolume.
  static constexpr int kMaxVolume = 5;
  void setVolume(int level);
  int volume() const { return volume_; }

  // A key click retunes the shared LEDC timer to its tone; put the carrier back.
  void ensureCarrier();

  // Underruns since start() (the ISR found the ring empty while audio was due).
  uint32_t underruns() const { return underruns_; }

  // ISR side (public only for the C callback).
  void isrTick();

 private:
  static constexpr uint32_t kRingSize = 8192;  // samples, power of two (~370 ms at 22 kHz)
  static constexpr uint32_t kMask = kRingSize - 1;
  static constexpr uint32_t kBits = 10;
  static constexpr uint32_t kCarrierHz = 78125;
  static constexpr uint16_t kMid = 1u << (kBits - 1);

  void push(uint16_t duty, const std::atomic<bool>& abort);

  uint16_t* ring_ = nullptr;
  volatile uint32_t head_ = 0;  // producer
  volatile uint32_t tail_ = 0;  // ISR
  volatile bool active_ = false;
  volatile uint32_t underruns_ = 0;
  gptimer_t* timer_ = nullptr;
  uint8_t channel_ = 0;
  uint8_t group_ = 0;
  bool running_ = false;
  int volume_ = 3;
  uint32_t sampleRate_ = 22050;
  // High-pass filter state (the buzzer cannot move air below a few hundred Hz).
  int32_t hpPrevIn_ = 0;
  int32_t hpPrevOut_ = 0;
};

}  // namespace ttsdemo
