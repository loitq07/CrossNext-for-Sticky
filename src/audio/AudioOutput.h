#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "AudioConfig.h"
#include "AudioEngine.h"
#if CROSSFADE_AUDIO_LE
#include "LeAudioLink.h"
#endif

namespace audio {

#if CROSSFADE_AUDIO_LE
class LeStream;
#endif

constexpr int kFeedFrames = 240;  // 5 ms at 48 kHz

enum class SinkWrite : uint8_t {
  Ok,
  Full,
  Inactive,
};

class OutputSink {
 public:
  virtual ~OutputSink() = default;
  virtual SinkWrite write(const int16_t* stereo, uint32_t frames) = 0;
};

enum class FeedStep : uint8_t {
  Idle,
  Dry,
  Sent,
  Full,
  Inactive,
};

enum class OutputRoute : uint8_t {
  Usb = 0,
  LeAudio = 1,
};

enum class OutputState : uint8_t {
  Off = 0,
  Unavailable,
  Failed,
  NoDevice,
  Ready,
};

class Output {
 public:
  static Output& get();
  static constexpr bool earbudsFor(const uint8_t) { return true; }
  static constexpr bool supportsWiredUsb() { return CROSSFADE_AUDIO_USB && CROSSFADE_AUDIO_WIRED; }
  static constexpr bool supportsLeAudio() { return CROSSFADE_AUDIO_LE != 0; }

  bool setRoute(OutputRoute r);
  OutputRoute route() const { return route_.load(); }
  uint32_t streamSampleRate() const;

  bool usbHostStarted() const { return usbStarted_.load(); }
  OutputState usbState() const;
  void usbProduct(char* out, size_t len) const;
  const char* usbLastError() const { return usbError_; }
  bool usbStart();

#if CROSSFADE_AUDIO_LE
  LeStream& leStream();
  void setLeLink(LeLink* link);
  LeLink* leLink() const;
  bool leStart();
  void leWatch();
  FeedStep leFeedOnce();
  int leEncodeOnce();
  bool leFeederBusy() const { return leFeederBusy_.load(); }
#endif

  bool startRoute();
  bool openAndStartStream(const std::atomic<bool>& abort, uint32_t timeoutMs = 15000);
  void writeStereo(const int16_t* stereo, uint32_t frames, const std::atomic<bool>& abort);
  void drain(const std::atomic<bool>& abort);
  void flushAndStop();
  void releaseEncoderIfOff();

  void setVolume(int percent);
  int volume() const { return volume_.load(); }
  bool isStreaming() const { return running_.load(); }

  void countUsbTransferError() { usbTransferErrors_.fetch_add(1); }
  uint32_t usbTransferErrors() const { return usbTransferErrors_.load(); }

 private:
  Output() = default;
  bool allocRing();

#if CROSSFADE_AUDIO_USB && CROSSFADE_AUDIO_WIRED
  bool usbOpenAndStartStream(const std::atomic<bool>& abort, uint32_t timeoutMs);
  void usbDrain(const std::atomic<bool>& abort);
  void usbFlushAndStop();
  uint32_t usbStreamRate() const { return usbStreamRate_.load(); }
 public:
  FeedStep usbFeedOnce();
 private:
#else
  bool usbOpenAndStartStream(const std::atomic<bool>&, uint32_t) { return false; }
  void usbDrain(const std::atomic<bool>&) {}
  void usbFlushAndStop() {}
  uint32_t usbStreamRate() const { return 48000; }
#endif

#if CROSSFADE_AUDIO_LE
  bool leOpenAndStartStream(const std::atomic<bool>& abort, uint32_t timeoutMs);
  void leDrain(const std::atomic<bool>& abort);
  void leFlushAndStop();
  void leApplyVolume();
  void leLogStats();
  void lePlatformStart();
  void lePlatformEncoder();
  void lePlatformEncoderRelease();
#endif

  uint8_t* ringMem_ = nullptr;
  RingBuffer ring_;
  int16_t feedBuf_[kFeedFrames * 2] = {};
  uint32_t feedHeldFrames_ = 0;

  std::atomic<OutputRoute> route_{(CROSSFADE_AUDIO_USB && CROSSFADE_AUDIO_WIRED) ? OutputRoute::Usb
                                                                                  : OutputRoute::LeAudio};
  std::atomic<bool> usbStarted_{false};
  std::atomic<uint32_t> usbStreamRate_{48000};
  std::atomic<uint32_t> usbTransferErrors_{0};
  std::atomic<bool> usbFeederBusy_{false};
  char usbError_[64] = {};

  std::atomic<bool> running_{false};
  std::atomic<int> volume_{35};

#if CROSSFADE_AUDIO_LE
  std::atomic<bool> leStarted_{false};
  std::atomic<bool> leFeederBusy_{false};
  std::atomic<bool> leWatchBusy_{false};
  std::atomic<int> leVolumeApplied_{-1};
  std::atomic<int> leAdoptVcs_{-1};
  uint32_t leVolumeSeen_[le::kLanes] = {};
  uint8_t leBudsSet_ = 0;
  uint8_t leLanesSeen_ = 0;
  bool lePresent_ = false;
  bool leWatchedOnce_ = false;
  uint32_t leVersionSeen_ = 0;
  unsigned long leStatsAt_ = 0;
  LeFrameEncoder* leEncoder_ = nullptr;
#endif
};

}  // namespace audio
