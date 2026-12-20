#if CROSSNEXT_TTS_DEMO
#include "BuzzerPcm.h"

#include <Arduino.h>
#include <BoardConfig.h>
#include <HalBuzzer.h>
#include <Logging.h>
#include <driver/gptimer.h>
#include <esp32-hal-ledc.h>
#include <esp32-hal-periman.h>
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <hal/ledc_ll.h>

#include <algorithm>
#include <atomic>

namespace ttsdemo {
namespace {

constexpr uint32_t kTimerResolutionHz = 10'000'000;  // 80 MHz / 8
constexpr uint32_t kBaseToneHz = 2000;                // Buzzer::begin()'s nominal frequency
constexpr int kGain[BuzzerPcm::kMaxVolume + 1] = {0, 1, 2, 3, 5, 8};
// First-order high-pass, a = RC / (RC + dt) for fc ~ 280 Hz at 22.05 kHz, in Q15.
constexpr int32_t kHighPassQ15 = 30343;
constexpr uint32_t kRampSamples = 441;  // 20 ms

uint8_t buzzerPin() { return static_cast<uint8_t>(BoardConfig::ACTIVE.audio.buzzer); }

ledc_channel_handle_t* buzzerBus() {
  return static_cast<ledc_channel_handle_t*>(perimanGetPinBus(buzzerPin(), ESP32_BUS_TYPE_LEDC));
}

bool IRAM_ATTR onAlarm(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* ctx) {
  static_cast<BuzzerPcm*>(ctx)->isrTick();
  return false;
}

volatile bool g_streaming = false;

}  // namespace

BuzzerPcm& BuzzerPcm::instance() {
  static BuzzerPcm pcm;
  return pcm;
}

void IRAM_ATTR BuzzerPcm::isrTick() {
  if (!active_) return;
  const uint32_t t = tail_;
  if (t == head_) {
    if (g_streaming) underruns_ = underruns_ + 1;
    return;  // hold the last duty: an empty ring must not click
  }
  const uint32_t duty = ring_[t & kMask];
  tail_ = t + 1;
  ledc_dev_t* hw = LEDC_LL_GET_HW();
  const auto mode = static_cast<ledc_mode_t>(group_);
  const auto ch = static_cast<ledc_channel_t>(channel_);
  ledc_ll_set_duty_int_part(hw, mode, ch, duty);
  ledc_ll_set_duty_start(hw, mode, ch);
  ledc_ll_ls_channel_update(hw, mode, ch);
}

bool BuzzerPcm::start(uint32_t sampleRate) {
  if (running_) return true;
  if (!BoardConfig::hasBuzzer()) {
    LOG_ERR("TTSPCM", "no buzzer on this board");
    return false;
  }
  auto& buzzer = HalBuzzer::device();
  if (!buzzer.begin()) {
    LOG_ERR("TTSPCM", "buzzer attach failed");
    return false;
  }
  if (ledcChangeFrequency(buzzerPin(), kCarrierHz, kBits) == 0) {
    LOG_ERR("TTSPCM", "carrier %lu Hz / %lu bit refused", static_cast<unsigned long>(kCarrierHz),
            static_cast<unsigned long>(kBits));
    return false;
  }
  ledc_channel_handle_t* bus = buzzerBus();
  if (!bus) {
    LOG_ERR("TTSPCM", "no LEDC bus on the buzzer pin");
    return false;
  }
  channel_ = bus->channel % SOC_LEDC_CHANNEL_NUM;
  group_ = bus->channel / SOC_LEDC_CHANNEL_NUM;
  ledcWrite(buzzerPin(), 0);  // silent; also programs the duty step registers the ISR reuses

  if (!ring_) {
    ring_ = static_cast<uint16_t*>(heap_caps_malloc(kRingSize * sizeof(uint16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (!ring_) {
      LOG_ERR("TTSPCM", "OOM: ring %u bytes", static_cast<unsigned>(kRingSize * sizeof(uint16_t)));
      return false;
    }
  }
  head_ = 0;
  tail_ = 0;
  underruns_ = 0;
  sampleRate_ = sampleRate ? sampleRate : 22050;

  gptimer_config_t cfg = {};
  cfg.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  cfg.direction = GPTIMER_COUNT_UP;
  cfg.resolution_hz = kTimerResolutionHz;
  if (gptimer_new_timer(&cfg, &timer_) != ESP_OK) {
    LOG_ERR("TTSPCM", "no free gptimer");
    timer_ = nullptr;
    return false;
  }
  gptimer_event_callbacks_t cbs = {};
  cbs.on_alarm = onAlarm;
  gptimer_alarm_config_t alarm = {};
  alarm.alarm_count = (kTimerResolutionHz + sampleRate_ / 2) / sampleRate_;
  alarm.reload_count = 0;
  alarm.flags.auto_reload_on_alarm = true;
  if (gptimer_register_event_callbacks(timer_, &cbs, this) != ESP_OK || gptimer_set_alarm_action(timer_, &alarm) != ESP_OK ||
      gptimer_enable(timer_) != ESP_OK) {
    LOG_ERR("TTSPCM", "gptimer setup failed");
    gptimer_del_timer(timer_);
    timer_ = nullptr;
    return false;
  }
  active_ = true;
  gptimer_start(timer_);
  running_ = true;
  LOG_INF("TTSPCM", "started: %lu Hz PCM, LEDC ch %u group %u, carrier %lu Hz", static_cast<unsigned long>(sampleRate_),
          channel_, group_, static_cast<unsigned long>(kCarrierHz));
  return true;
}

void BuzzerPcm::stop() {
  if (!running_) return;
  active_ = false;
  g_streaming = false;
  if (timer_) {
    gptimer_stop(timer_);
    gptimer_disable(timer_);
    gptimer_del_timer(timer_);
    timer_ = nullptr;
  }
  ledcWrite(buzzerPin(), 0);
  ledcChangeFrequency(buzzerPin(), kBaseToneHz, kBits);
  if (ring_) {
    heap_caps_free(ring_);
    ring_ = nullptr;
  }
  running_ = false;
  LOG_INF("TTSPCM", "stopped (%lu underruns)", static_cast<unsigned long>(underruns_));
}

void BuzzerPcm::ensureCarrier() {
  if (!running_) return;
  ledc_channel_handle_t* bus = buzzerBus();
  if (bus && (bus->freq_hz != kCarrierHz || bus->channel_resolution != kBits)) {
    ledcChangeFrequency(buzzerPin(), kCarrierHz, kBits);
  }
}

void BuzzerPcm::setVolume(int level) { volume_ = std::clamp(level, 0, kMaxVolume); }

void BuzzerPcm::push(uint16_t duty, const std::atomic<bool>& abort) {
  while ((head_ - tail_) >= kRingSize) {
    if (abort.load(std::memory_order_relaxed) || !running_) return;
    vTaskDelay(1);
  }
  ring_[head_ & kMask] = duty;
  std::atomic_thread_fence(std::memory_order_release);
  head_ = head_ + 1;
}

void BuzzerPcm::write(const int16_t* samples, size_t count, const std::atomic<bool>& abort) {
  if (!running_ || !ring_) return;
  const int gain = kGain[volume_];
  constexpr int32_t kLimit = kMid - 1;
  for (size_t i = 0; i < count; ++i) {
    if (abort.load(std::memory_order_relaxed)) return;
    const int32_t x = samples[i];
    const int32_t y = ((hpPrevOut_ + x - hpPrevIn_) * kHighPassQ15) >> 15;
    hpPrevIn_ = x;
    hpPrevOut_ = y;
    const int32_t offset = std::clamp<int32_t>((y * gain) >> 6, -kLimit, kLimit);
    push(static_cast<uint16_t>(kMid + offset), abort);
  }
}

void BuzzerPcm::drain(const std::atomic<bool>& abort) {
  while (running_ && head_ != tail_ && !abort.load(std::memory_order_relaxed)) vTaskDelay(2);
}

void BuzzerPcm::clear() {
  if (!running_) return;
  active_ = false;
  vTaskDelay(1);  // let an ISR already running finish with the old tail
  head_ = tail_;
  ledcWrite(buzzerPin(), 0);
  g_streaming = false;
  active_ = true;
}

void BuzzerPcm::rampUp() {
  if (!running_ || g_streaming) return;
  static const std::atomic<bool> kNever{false};
  hpPrevIn_ = hpPrevOut_ = 0;
  for (uint32_t i = 1; i <= kRampSamples; ++i) push(static_cast<uint16_t>(kMid * i / kRampSamples), kNever);
  g_streaming = true;
}

void BuzzerPcm::rampDown(const std::atomic<bool>& abort) {
  if (!running_ || !g_streaming) return;
  for (uint32_t i = kRampSamples; i-- > 0;) push(static_cast<uint16_t>(kMid * i / kRampSamples), abort);
  drain(abort);
  g_streaming = false;
}

}  // namespace ttsdemo

#endif  // CROSSNEXT_TTS_DEMO
