#include "AudioConfig.h"

#if CROSSFADE_AUDIO

#include "AudioOutput.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/idf_additions.h>
#include <freertos/task.h>

#include <algorithm>
#include <cstring>

#include "AudioLog.h"

#if CROSSFADE_AUDIO_LE
#include "LeAudioStream.h"
#include "LeLc3.h"

// Required by src/leaudio/manager.cpp HookSetup.
void (*audioEarbudsRouteHook)(bool earbuds) = nullptr;
#endif

namespace audio {
namespace {

constexpr uint32_t kRingBytes = 96000;  // 500 ms at 48 kHz 16-bit stereo
constexpr unsigned long kStatsEveryMs = 10000;

#if CROSSFADE_AUDIO_LE
LeStream g_leStream;
Lc3Encoder g_lc3;

std::atomic<bool> g_encoderQuit{false};
std::atomic<bool> g_encoderParked{false};
bool g_encoderStackPsram = false;
TaskHandle_t g_encoderTask = nullptr;
TaskHandle_t g_feederTask = nullptr;

bool budPresent(const LeBudStatus& b) {
  return b.volumeSet &&
         (b.state == LeBudState::Connected || b.state == LeBudState::Starting || b.state == LeBudState::Streaming);
}

const char* stateName(const LeBudState s) {
  switch (s) {
    case LeBudState::Absent:
      return "absent";
    case LeBudState::Searching:
      return "searching";
    case LeBudState::Connecting:
      return "connecting";
    case LeBudState::Securing:
      return "securing";
    case LeBudState::Configuring:
      return "configuring";
    case LeBudState::Connected:
      return "connected";
    case LeBudState::Starting:
      return "starting";
    case LeBudState::Streaming:
      return "streaming";
    case LeBudState::Stopping:
      return "stopping";
    case LeBudState::Failed:
      return "failed";
  }
  return "?";
}

void leFeederTask(void*) {
  Output& out = Output::get();
  for (;;) {
    if (out.route() != OutputRoute::LeAudio) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    const FeedStep step = out.leFeedOnce();
    switch (step) {
      case FeedStep::Sent:
        break;
      case FeedStep::Full:
        vTaskDelay(pdMS_TO_TICKS(3));
        break;
      case FeedStep::Dry:
        vTaskDelay(pdMS_TO_TICKS(2));
        break;
      case FeedStep::Inactive:
      case FeedStep::Idle:
        vTaskDelay(pdMS_TO_TICKS(10));
        break;
    }
  }
}

void leEncoderTask(void*) {
  Output& out = Output::get();
  for (;;) {
    if (g_encoderQuit.load()) {
      g_encoderParked = true;
      vTaskSuspend(nullptr);
    }
    out.leEncodeOnce();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}
#endif

}  // namespace

#if CROSSFADE_AUDIO_LE
__attribute__((weak)) LeLink* defaultLeLink() { return nullptr; }
#endif

Output& Output::get() {
  static Output instance;
  return instance;
}

bool Output::allocRing() {
  if (ringMem_) return true;
  ringMem_ = static_cast<uint8_t*>(allocate(kRingBytes));
  if (!ringMem_) {
    log::line("audio: no memory for ring buffer");
    return false;
  }
  ring_.init(ringMem_, kRingBytes);
  return true;
}

bool Output::setRoute(const OutputRoute r) {
  if (r == route_.load()) return true;
  if (r == OutputRoute::Usb && !supportsWiredUsb()) return false;
  if (r == OutputRoute::LeAudio && !supportsLeAudio()) return false;
  // Once USB OTG takes the PHY or LE radio is running in this boot, switching requires reboot.
  if (r == OutputRoute::LeAudio && usbStarted_.load()) return false;
  if (r == OutputRoute::Usb && leStarted_.load()) {
    if (LeLink* link = leLink()) {
      if (link->radioUp()) return false;
    }
  }
  flushAndStop();
  route_.store(r);
  return true;
}

uint32_t Output::streamSampleRate() const {
  if (route_.load() == OutputRoute::Usb && supportsWiredUsb()) {
    return usbStreamRate();
  }
#if CROSSFADE_AUDIO_LE
  return le::kRate;
#else
  return 48000;
#endif
}

#if !(CROSSFADE_AUDIO_USB && CROSSFADE_AUDIO_WIRED)
OutputState Output::usbState() const { return OutputState::Unavailable; }
void Output::usbProduct(char* out, size_t len) const {
  if (out && len) out[0] = '\0';
}
bool Output::usbStart() { return false; }
#endif

bool Output::startRoute() {
  if (route_.load() == OutputRoute::Usb && supportsWiredUsb()) return usbStart();
#if CROSSFADE_AUDIO_LE
  return leStart();
#else
  return false;
#endif
}

bool Output::openAndStartStream(const std::atomic<bool>& abort, const uint32_t timeoutMs) {
  if (route_.load() == OutputRoute::Usb && supportsWiredUsb()) {
    return usbOpenAndStartStream(abort, timeoutMs);
  }
#if CROSSFADE_AUDIO_LE
  return leOpenAndStartStream(abort, timeoutMs);
#else
  (void)abort;
  (void)timeoutMs;
  return false;
#endif
}

void Output::writeStereo(const int16_t* stereo, uint32_t frames, const std::atomic<bool>& abort) {
  if (!stereo || frames == 0 || !running_.load()) return;
  const uint8_t* p = reinterpret_cast<const uint8_t*>(stereo);
  uint32_t leftBytes = frames * 4u;
  while (leftBytes > 0 && !abort.load() && running_.load()) {
    const uint32_t wrote = ring_.write(p, leftBytes);
    p += wrote;
    leftBytes -= wrote;
    if (leftBytes > 0) vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void Output::drain(const std::atomic<bool>& abort) {
  if (route_.load() == OutputRoute::Usb && supportsWiredUsb()) {
    usbDrain(abort);
    return;
  }
#if CROSSFADE_AUDIO_LE
  leDrain(abort);
#else
  (void)abort;
#endif
}

void Output::flushAndStop() {
  if (route_.load() == OutputRoute::Usb && supportsWiredUsb()) {
    usbFlushAndStop();
    return;
  }
#if CROSSFADE_AUDIO_LE
  leFlushAndStop();
#else
  running_ = false;
  ring_.clear();
  feedHeldFrames_ = 0;
#endif
}

void Output::setVolume(const int percent) {
  const int p = std::max(0, std::min(100, percent));
  volume_.store(p);
}

#if CROSSFADE_AUDIO_LE
LeStream& Output::leStream() { return g_leStream; }

Lc3Encoder& leDefaultLc3() { return g_lc3; }

void Output::setLeLink(LeLink* link) {
  g_leStream.setLink(link);
  leWatchedOnce_ = false;
}

LeLink* Output::leLink() const { return g_leStream.link(); }

bool Output::leStart() {
  if (route_.load() != OutputRoute::LeAudio && usbStarted_.load()) return false;
  if (!allocRing()) return false;
  if (!g_leStream.init()) {
    log::line("earbuds: no memory for LE stream FIFO");
    return false;
  }
  if (!g_leStream.link()) g_leStream.setLink(defaultLeLink());
  lePlatformStart();
  if (!leStarted_.exchange(true)) {
    leWatchedOnce_ = false;
    leWatch();
  }
  return g_leStream.link() != nullptr;
}

bool Output::leOpenAndStartStream(const std::atomic<bool>& abort, const uint32_t timeoutMs) {
  if (!leStart()) return false;
  LeLink* link = leLink();
  if (!link) return false;

  LeLinkStatus ls;
  link->status(ls);
  if (!ls.available || ls.wifi) return false;

  const uint8_t upNow = g_leStream.lanes();
  if (upNow == 3 || (upNow != 0 && !ls.joining)) {
    running_ = true;
    return true;
  }

  link->startStream();
  const unsigned long t0 = millis();
  while (!abort.load() && millis() - t0 < timeoutMs) {
    leWatch();
    link->status(ls);
    const uint8_t lanes = g_leStream.lanes();
    if (lanes != 0 && !ls.joining) {
      running_ = true;
      leVolumeApplied_ = -1;
      leApplyVolume();
      log::line("earbuds TTS stream ready in %lu ms (lanes=%u)", millis() - t0, lanes);
      return true;
    }
    if (ls.wifi || !ls.available) break;
    if (!ls.saved && !budPresent(ls.bud[0]) && !budPresent(ls.bud[1])) break;
    const bool anyBusy = (ls.bud[0].state == LeBudState::Searching || ls.bud[0].state == LeBudState::Connecting ||
                          ls.bud[0].state == LeBudState::Securing || ls.bud[0].state == LeBudState::Configuring ||
                          ls.bud[0].state == LeBudState::Starting || ls.bud[1].state == LeBudState::Searching ||
                          ls.bud[1].state == LeBudState::Connecting || ls.bud[1].state == LeBudState::Securing ||
                          ls.bud[1].state == LeBudState::Configuring || ls.bud[1].state == LeBudState::Starting ||
                          ls.joining || ls.reconnect == LeReconnect::Looking);
    if (!anyBusy && !budPresent(ls.bud[0]) && !budPresent(ls.bud[1]) && millis() - t0 > 500) break;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  return false;
}

void Output::leDrain(const std::atomic<bool>& abort) {
  const unsigned long t0 = millis();
  while (!abort.load() && running_.load() && millis() - t0 < 2500) {
    if (ring_.available() == 0 && feedHeldFrames_ == 0 && g_leStream.queuedMs() == 0) break;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  running_ = false;
  if (LeLink* link = leLink()) link->stopStream();
}

void Output::leFlushAndStop() {
  running_ = false;
  for (int i = 0; i < 100 && leFeederBusy_.load(); i++) vTaskDelay(pdMS_TO_TICKS(2));
  ring_.clear();
  feedHeldFrames_ = 0;
  g_leStream.requestFlush();
  if (LeLink* link = leLink()) link->stopStream();
}

void Output::releaseEncoderIfOff() { leWatch(); }

void Output::leApplyVolume() {
  LeLink* link = leLink();
  if (!link) return;
  const int adopt = leAdoptVcs_.exchange(-1);
  if (adopt >= 0) {
    link->requestVolume(static_cast<uint8_t>(adopt));
    return;
  }
  const int want = volume_.load();
  if (want == leVolumeApplied_.load()) return;
  leVolumeApplied_ = want;
  const uint8_t vcs = le::vcsFromPercent(want);
  link->requestVolume(vcs);
}

void Output::leWatch() {
  if (leWatchBusy_.exchange(true)) return;
  LeLink* link = leLink();
  if (leEncoder_ && link && !link->radioUp()) lePlatformEncoderRelease();
  if (!link) {
    leWatchBusy_ = false;
    return;
  }
  LeLinkStatus ls;
  link->status(ls);
  if (leWatchedOnce_ && ls.version == leVersionSeen_) {
    leWatchBusy_ = false;
    return;
  }
  leVersionSeen_ = ls.version;
  leWatchedOnce_ = true;

  uint8_t lanes = 0;
  bool present = false;
  for (int i = 0; i < le::kLanes; i++) {
    if (leStreaming(ls.bud[i])) lanes |= static_cast<uint8_t>(1u << i);
    present = present || budPresent(ls.bud[i]);
  }
  if (lanes && g_encoderQuit.load()) lePlatformEncoderRelease();
  if (lanes && !leEncoder_) lePlatformEncoder();

  int adopted = -1;
  uint8_t budsSet = 0;
  for (int i = 0; i < le::kLanes; i++) {
    const LeBudStatus& b = ls.bud[i];
    if (budPresent(b)) budsSet |= static_cast<uint8_t>(1u << i);
    if (b.volumeChanges == leVolumeSeen_[i]) continue;
    leVolumeSeen_[i] = b.volumeChanges;
    if (!budPresent(b) || b.volume < 0 || !b.volumeByBud) continue;
    if (adopted < 0) {
      adopted = le::percentFromVcs(static_cast<uint8_t>(b.volume));
      volume_ = adopted;
      leVolumeApplied_ = adopted;
      leAdoptVcs_ = b.volume;
    }
  }
  if (budsSet & ~leBudsSet_) leVolumeApplied_ = -1;
  leBudsSet_ = budsSet;

  const bool gone = lePresent_ && !present;
  const bool streamLost = !gone && leLanesSeen_ && !lanes && running_.load();
  leLanesSeen_ = lanes;
  if (gone || streamLost) {
    running_ = false;
    g_leStream.requestFlush();
  }
  lePresent_ = present;
  leWatchBusy_ = false;

  if (streamLost || gone) {
    log::line("earbuds %s (%s / %s)", gone ? "gone" : "stream stopped",
              ls.bud[0].detail[0] ? ls.bud[0].detail : stateName(ls.bud[0].state),
              ls.bud[1].detail[0] ? ls.bud[1].detail : stateName(ls.bud[1].state));
  }
}

FeedStep Output::leFeedOnce() {
  leWatch();
  leApplyVolume();
  if (!running_.load()) return FeedStep::Idle;
  if (g_leStream.lanes() == 0) return FeedStep::Inactive;

  leFeederBusy_ = true;
  if (feedHeldFrames_ == 0) {
    const uint32_t availFrames = ring_.available() / 4u;
    if (availFrames == 0) {
      leFeederBusy_ = false;
      return FeedStep::Dry;
    }
    const uint32_t take = std::min<uint32_t>(availFrames, kFeedFrames);
    ring_.read(feedBuf_, take * 4u);
    feedHeldFrames_ = take;
  }
  const SinkWrite sw = g_leStream.write(feedBuf_, feedHeldFrames_);
  leFeederBusy_ = false;
  if (sw == SinkWrite::Ok) {
    feedHeldFrames_ = 0;
    return FeedStep::Sent;
  }
  if (sw == SinkWrite::Full) return FeedStep::Full;
  return FeedStep::Inactive;
}

int Output::leEncodeOnce() {
  const bool playing = running_.load();
  const int done = leEncoder_ ? g_leStream.encodePass(*leEncoder_, playing) : 0;
  leLogStats();
  return done;
}

void Output::leLogStats() {
  const unsigned long now = millis();
  if (now - leStatsAt_ < kStatsEveryMs) return;
  leStatsAt_ = now;
  LeStream::Stats st;
  g_leStream.takeStats(st);
  const uint32_t frames = st.frames[0] + st.frames[1];
  if (frames == 0 && st.dry == 0 && st.lateSkips == 0 && st.flushes == 0) return;
  log::line("le 10 s: frames L %lu R %lu, dry %lu, late %lu, fails %lu",
            static_cast<unsigned long>(st.frames[0]), static_cast<unsigned long>(st.frames[1]),
            static_cast<unsigned long>(st.dry), static_cast<unsigned long>(st.lateSkips),
            static_cast<unsigned long>(st.encodeFails));
}

void Output::lePlatformStart() {
  if (g_feederTask) return;
  if (xTaskCreatePinnedToCoreWithCaps(leFeederTask, "le_feed", 4096, nullptr, 6, &g_feederTask, 0,
                                      MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS)
    xTaskCreatePinnedToCore(leFeederTask, "le_feed", 4096, nullptr, 6, &g_feederTask, 0);
}

void Output::lePlatformEncoder() {
  constexpr uint32_t kStack = 10240;
  if (!g_lc3.init(false)) {
    log::line("earbuds: no memory for LC3 encoders");
    return;
  }
  leEncoder_ = &g_lc3;
  g_encoderQuit = false;
  g_encoderParked = false;
  BaseType_t ok = xTaskCreatePinnedToCoreWithCaps(leEncoderTask, "le_lc3", kStack, nullptr, 5, &g_encoderTask, 1,
                                                  MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  const bool stackIn = ok != pdPASS &&
                       xTaskCreatePinnedToCore(leEncoderTask, "le_lc3", kStack, nullptr, 5, &g_encoderTask, 1) == pdPASS;
  if (stackIn) ok = pdPASS;
  g_encoderStackPsram = !stackIn;
  if (ok != pdPASS) g_encoderTask = nullptr;
  const bool split = ok == pdPASS && g_lc3.applyDefault() && g_lc3.split();
  log::line("earbuds encoder: LC3 states in PSRAM, ENC %s | internal RAM free %u, largest %u",
            split ? "SPLIT" : "ONE", static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
            static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)));
}

void Output::lePlatformEncoderRelease() {
  if (g_encoderTask) {
    g_encoderQuit = true;
    for (int i = 0; i < 100 && !g_encoderParked.load(); i++) vTaskDelay(pdMS_TO_TICKS(5));
    if (g_encoderParked.load()) vTaskDelay(pdMS_TO_TICKS(20));
    if (!g_encoderParked.load()) return;
    if (g_encoderStackPsram)
      vTaskDeleteWithCaps(g_encoderTask);
    else
      vTaskDelete(g_encoderTask);
    g_encoderTask = nullptr;
  }
  g_encoderQuit = false;
  g_encoderParked = false;
  leEncoder_ = nullptr;
  Lc3Encoder::stopHelper();
  g_lc3.release();
}
#else
void Output::releaseEncoderIfOff() {}
#endif

}  // namespace audio

#endif  // CROSSFADE_AUDIO
