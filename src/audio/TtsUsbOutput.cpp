#include "AudioConfig.h"

#if CROSSFADE_AUDIO && CROSSFADE_AUDIO_USB && CROSSFADE_AUDIO_WIRED

#include "AudioOutput.h"

#include <Arduino.h>
#include <UsbHostRebuild.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/idf_additions.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <usb/uac_host.h>
#include <usb/usb_host.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "AudioLock.h"
#include "AudioLog.h"
#if CROSSFADE_AUDIO_LE
#include "leaudio/LeAudioRadio.h"
#endif

namespace audio {
namespace {

constexpr size_t kUacBufferBytes = 28800;  // 150 ms at 48 kHz 16-bit stereo
constexpr size_t kUsbMinInternal = 20 * 1024;
constexpr size_t kUsbMinBlock = 8 * 1024;

struct UsbState {
  SemaphoreHandle_t devMutex = nullptr;
  usb_host_client_handle_t client = nullptr;
  uac_host_device_handle_t uac = nullptr;
  std::atomic<int> txAddr{-1};
  std::atomic<int> txIface{-1};
  std::atomic<bool> gone{false};
  std::atomic<bool> started{false};
  std::atomic<bool> suspended{true};
  uint8_t channels = 2;
  uint8_t subframe = 2;
  uint8_t bits = 16;
  bool hasMute = false;
  bool hasVolume = true;
  uint32_t targetRate = 48000;
  uint32_t activeRate = 0;
  int volumeApplied = -1;
};

UsbState g_usb;
SpinLock g_usbStatusLock;
OutputState g_usbState = OutputState::Off;
char g_usbProduct[40] = {};
uint32_t g_usbRates[6] = {};
uint8_t g_usbRateCount = 0;
vprintf_like_t g_prevLogVprintf = nullptr;

class DevLock {
 public:
  DevLock() {
    if (g_usb.devMutex) xSemaphoreTake(g_usb.devMutex, portMAX_DELAY);
  }
  ~DevLock() {
    if (g_usb.devMutex) xSemaphoreGive(g_usb.devMutex);
  }
  DevLock(const DevLock&) = delete;
  DevLock& operator=(const DevLock&) = delete;
};

int usbLogCapture(const char* fmt, va_list args) {
  char buf[160];
  vsnprintf(buf, sizeof(buf), fmt, args);
  size_t len = strlen(buf);
  while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) buf[--len] = '\0';
  static const char* const kTags[] = {"ENUM", "HUB", "USBH", "HCD DWC", "USB HOST", "usb_phy", "EXT_HUB", "EXT_PORT", "uac_host"};
  for (const char* tag : kTags) {
    if (strstr(buf, tag)) {
      log::line("usb: %s", buf);
      return static_cast<int>(len);
    }
  }
  return g_prevLogVprintf ? g_prevLogVprintf(fmt, args) : static_cast<int>(len);
}

#if CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
bool acceptEveryDevice(const usb_device_desc_t*, uint8_t*) { return true; }
#endif

void clientEvent(const usb_host_client_event_msg_t*, void*) {}

void uacDriverEvent(const uint8_t addr, const uint8_t iface, const uac_host_driver_event_t event, void*) {
  if (event == UAC_HOST_DRIVER_EVENT_TX_CONNECTED) {
    g_usb.txIface = iface;
    g_usb.txAddr = addr;
  }
}

void uacDeviceEvent(uac_host_device_handle_t, const uac_host_device_event_t event, void*) {
  if (event == UAC_HOST_DEVICE_EVENT_TRANSFER_ERROR) {
    Output::get().countUsbTransferError();
  } else if (event == UAC_HOST_DRIVER_EVENT_DISCONNECTED) {
    g_usb.gone = true;
  }
}

void libTask(void*) {
  for (;;) {
    uint32_t flags = 0;
    usb_host_lib_handle_events(portMAX_DELAY, &flags);
    if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
  }
}

uint32_t pickPreferredRate(const uint32_t* rates, const uint8_t count) {
  static constexpr uint32_t kPrefs[] = {48000, 44100, 32000, 22050, 16000};
  for (uint32_t pref : kPrefs) {
    for (uint8_t i = 0; i < count; ++i) {
      if (rates[i] == pref) return pref;
    }
  }
  return count > 0 ? rates[0] : 48000;
}

bool chooseAlt(uac_host_device_handle_t handle) {
  uac_host_dev_info_t info = {};
  if (uac_host_get_device_info(handle, &info) != ESP_OK) return false;

  int best = -1;
  int bestScore = -1;
  uac_host_dev_alt_param_t chosen = {};
  for (int alt = 1; alt <= info.iface_alt_num; alt++) {
    uac_host_dev_alt_param_t p = {};
    if (uac_host_get_device_alt_param(handle, static_cast<uint8_t>(alt), &p) != ESP_OK) continue;
    if (p.channels < 1 || p.channels > 2 || p.subframe_size < 2 || p.subframe_size > 4) continue;
    const int score = (p.bit_resolution == 16 ? 100 : 0) + (p.channels == 2 ? 10 : 0);
    if (score > bestScore) {
      bestScore = score;
      best = alt;
      chosen = p;
    }
  }
  if (best < 0) return false;

  uint32_t rates[6] = {};
  uint8_t rateCount = 0;
  if (chosen.sample_freq_type == 0) {
    static constexpr uint32_t kWanted[] = {48000, 44100, 32000, 22050, 16000};
    for (uint32_t r : kWanted) {
      if (chosen.sample_freq_lower <= r && r <= chosen.sample_freq_upper && rateCount < 6) {
        rates[rateCount++] = r;
      }
    }
  } else {
    const int n = std::min<int>(chosen.sample_freq_type, UAC_FREQ_NUM_MAX);
    for (int i = 0; i < n && rateCount < 6; i++) {
      if (chosen.sample_freq[i] >= 8000 && chosen.sample_freq[i] <= 96000) {
        rates[rateCount++] = chosen.sample_freq[i];
      }
    }
  }
  if (rateCount == 0) return false;

  char prod[40] = {};
  int j = 0;
  for (int i = 0; i < UAC_STR_DESC_MAX_LENGTH && info.iProduct[i] && j < static_cast<int>(sizeof(prod)) - 1; i++) {
    const wchar_t c = info.iProduct[i];
    prod[j++] = (c >= 32 && c < 127) ? static_cast<char>(c) : '?';
  }
  prod[j] = '\0';
  if (j == 0) std::strncpy(prod, "USB Audio DAC", sizeof(prod) - 1);

  g_usb.channels = chosen.channels;
  g_usb.subframe = chosen.subframe_size;
  g_usb.bits = chosen.bit_resolution;
  g_usb.targetRate = pickPreferredRate(rates, rateCount);

  SpinLock::Guard guard(g_usbStatusLock);
  std::memcpy(g_usbProduct, prod, sizeof(g_usbProduct));
  std::memcpy(g_usbRates, rates, sizeof(g_usbRates));
  g_usbRateCount = rateCount;
  return true;
}

void openOutput() {
  const int addr = g_usb.txAddr.exchange(-1);
  if (addr < 0) return;
  const int iface = g_usb.txIface.load();

  uac_host_device_config_t config = {};
  config.addr = static_cast<uint8_t>(addr);
  config.iface_num = static_cast<uint8_t>(iface);
  config.buffer_size = kUacBufferBytes;
  config.buffer_threshold = 0;
  config.callback = uacDeviceEvent;
  config.callback_arg = nullptr;

  uac_host_device_handle_t handle = nullptr;
  const esp_err_t err = uac_host_device_open(&config, &handle);
  const bool ok = (err == ESP_OK) && handle && chooseAlt(handle);
  if (ok) {
    uac_host_crossink_info_t ci = {};
    uac_host_crossink_get_info(handle, &ci);
    {
      DevLock lock;
      g_usb.uac = handle;
      g_usb.hasMute = ci.mute_ch_map != 0;
      g_usb.hasVolume = (ci.feature_unit != 0 && ci.vol_ch_map != 0);
      g_usb.started = false;
      g_usb.suspended = true;
      g_usb.activeRate = 0;
      g_usb.volumeApplied = -1;
    }
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::Ready;
    log::trace("usb audio ready: %s (%dch %dbit, rate %lu Hz, vol=%d)", g_usbProduct, g_usb.channels, g_usb.bits,
               static_cast<unsigned long>(g_usb.targetRate), g_usb.hasVolume ? 1 : 0);
  } else {
    if (handle) uac_host_device_close(handle);
    log::trace("usb audio open failed: %s (iface %d)", esp_err_to_name(err != ESP_OK ? err : ESP_FAIL), iface);
  }
}

void closeGoneOutput() {
  if (!g_usb.gone.exchange(false)) return;
  Output::get().flushAndStop();
  {
    DevLock lock;
    if (g_usb.uac) {
      if (g_usb.started.load()) uac_host_device_stop(g_usb.uac);
      uac_host_device_close(g_usb.uac);
    }
    g_usb.uac = nullptr;
    g_usb.started = false;
    g_usb.suspended = true;
    g_usb.activeRate = 0;
  }
  SpinLock::Guard guard(g_usbStatusLock);
  g_usbState = OutputState::NoDevice;
  g_usbProduct[0] = '\0';
  g_usbRateCount = 0;
  log::trace("usb audio disconnected");
}

void applyVolume() {
  const int want = Output::get().volume();
  DevLock lock;
  if (!g_usb.uac || !g_usb.started.load() || !g_usb.hasVolume || g_usb.volumeApplied == want) return;
  uac_host_device_set_volume(g_usb.uac, static_cast<uint8_t>(want));
  g_usb.volumeApplied = want;
}

void controlTask(void*) {
  for (;;) {
    usb_host_client_handle_events(g_usb.client, pdMS_TO_TICKS(20));
    closeGoneOutput();
    openOutput();
    applyVolume();
  }
}

uint32_t toDevice(const int16_t* in, const uint32_t frames, uint8_t* out, const int swVolPercent) {
  const bool applySwScale = !g_usb.hasVolume && swVolPercent < 100;
  if (!applySwScale && g_usb.channels == 2 && g_usb.subframe == 2) {
    std::memcpy(out, in, frames * 4);
    return frames * 4;
  }
  uint8_t* p = out;
  for (uint32_t i = 0; i < frames; i++) {
    for (int c = 0; c < g_usb.channels; c++) {
      int32_t s = g_usb.channels == 1 ? (static_cast<int32_t>(in[2 * i]) + in[2 * i + 1]) / 2 : in[2 * i + c];
      if (applySwScale) s = (s * swVolPercent) / 100;
      const int32_t s32 = s << 16;
      for (int b = 0; b < g_usb.subframe; b++) {
        *p++ = static_cast<uint8_t>(s32 >> (8 * (4 - g_usb.subframe + b)));
      }
    }
  }
  return static_cast<uint32_t>(p - out);
}

void usbFeederTask(void*) {
  Output& out = Output::get();
  for (;;) {
    if (out.route() != OutputRoute::Usb) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    const FeedStep step = out.usbFeedOnce();
    switch (step) {
      case FeedStep::Sent:
        break;
      case FeedStep::Full:
        vTaskDelay(pdMS_TO_TICKS(2));
        break;
      case FeedStep::Dry:
        vTaskDelay(pdMS_TO_TICKS(2));
        break;
      case FeedStep::Inactive:
      case FeedStep::Idle:
        vTaskDelay(pdMS_TO_TICKS(8));
        break;
    }
  }
}

bool createUsbTask(TaskFunction_t fn, const char* name, const uint32_t stack, const UBaseType_t prio) {
  if (xTaskCreatePinnedToCoreWithCaps(fn, name, stack, nullptr, prio, nullptr, 0,
                                      MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS) {
    return true;
  }
  return xTaskCreatePinnedToCore(fn, name, stack, nullptr, prio, nullptr, 0) == pdPASS;
}

uint32_t usbQueuedMs() {
  DevLock lock;
  if (!g_usb.uac || !g_usb.started.load() || g_usb.suspended.load() || g_usb.activeRate == 0) return 0;
  size_t bytes = 0;
  if (uac_host_crossink_tx_queued(g_usb.uac, &bytes) != ESP_OK) return 0;
  const uint32_t frameBytes = static_cast<uint32_t>(g_usb.channels) * g_usb.subframe;
  return static_cast<uint32_t>(static_cast<uint64_t>(bytes) * 1000 /
                               (std::max<uint32_t>(1, frameBytes) * g_usb.activeRate));
}

}  // namespace

OutputState Output::usbState() const {
  SpinLock::Guard guard(g_usbStatusLock);
  return g_usbState;
}

void Output::usbProduct(char* out, const size_t len) const {
  if (!out || len == 0) return;
  SpinLock::Guard guard(g_usbStatusLock);
  std::snprintf(out, len, "%s", g_usbProduct);
}

bool Output::usbStart() {
  if (usbStarted_.exchange(true)) {
    SpinLock::Guard guard(g_usbStatusLock);
    return g_usbState != OutputState::Failed;
  }

#if CROSSFADE_AUDIO_LE
  if (leaudio::radioClaimed()) {
    std::snprintf(usbError_, sizeof(usbError_), "Bluetooth LE Audio đang bật (cần khởi động lại)");
    usbStarted_ = false;
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::Failed;
    return false;
  }
#endif

  if (!allocRing()) {
    std::snprintf(usbError_, sizeof(usbError_), "Không đủ bộ nhớ đệm âm thanh");
    usbStarted_ = false;
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::Failed;
    return false;
  }

  const size_t freeIn = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  const size_t largestIn = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if (freeIn < kUsbMinInternal || largestIn < kUsbMinBlock) {
    std::snprintf(usbError_, sizeof(usbError_), "Thiếu RAM nội để bật USB Host (%u KB)",
                  static_cast<unsigned>(freeIn / 1024));
    usbStarted_ = false;
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::Failed;
    return false;
  }

  if (!g_usb.devMutex) g_usb.devMutex = xSemaphoreCreateMutex();
  if (!g_prevLogVprintf) {
    g_prevLogVprintf = esp_log_set_vprintf(usbLogCapture);
    for (const char* tag : {"ENUM", "HUB", "USBH", "HCD DWC", "USB HOST", "usb_phy", "EXT_HUB", "EXT_PORT", "uac_host"}) {
      esp_log_level_set(tag, ESP_LOG_WARN);
    }
  }

  usb_host_config_t hostConfig = {};
  hostConfig.skip_phy_setup = false;
  hostConfig.root_port_unpowered = false;
  hostConfig.intr_flags = ESP_INTR_FLAG_LEVEL1;
#if CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
  hostConfig.enum_filter_cb = acceptEveryDevice;
#endif
  esp_err_t err = usb_host_install(&hostConfig);
  if (err == ESP_OK && !createUsbTask(libTask, "usb_lib", 4096, 5)) {
    err = ESP_ERR_NO_MEM;
    usb_host_uninstall();
  }
  if (err == ESP_OK) {
    usb_host_client_config_t clientConfig = {};
    clientConfig.is_synchronous = false;
    clientConfig.max_num_event_msg = 8;
    clientConfig.async.client_event_callback = clientEvent;
    clientConfig.async.callback_arg = nullptr;
    err = usb_host_client_register(&clientConfig, &g_usb.client);
  }
  if (err == ESP_OK) {
    uac_host_driver_config_t uacConfig = {};
    uacConfig.create_background_task = true;
    uacConfig.task_priority = 5;
    uacConfig.stack_size = 4096;
    uacConfig.core_id = 0;
    uacConfig.callback = uacDriverEvent;
    uacConfig.callback_arg = nullptr;
    err = uac_host_install(&uacConfig);
  }
  if (err != ESP_OK) {
    std::snprintf(usbError_, sizeof(usbError_), "Lỗi USB Host: %s", esp_err_to_name(err));
    usbStarted_ = false;
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::Failed;
    return false;
  }

  {
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::NoDevice;
  }

  if (!createUsbTask(controlTask, "usb_audio", 6144, 4) || !createUsbTask(usbFeederTask, "usb_feed", 4096, 6)) {
    std::snprintf(usbError_, sizeof(usbError_), "Không tạo được tác vụ USB Audio");
    usbStarted_ = false;
    SpinLock::Guard guard(g_usbStatusLock);
    g_usbState = OutputState::Failed;
    return false;
  }

  usbError_[0] = '\0';
  log::trace("USB host started (ctrl max %d)",
             crossink_usb_host_ctrl_max > 0 ? crossink_usb_host_ctrl_max : CONFIG_USB_HOST_CONTROL_TRANSFER_MAX_SIZE);
  return true;
}

bool Output::usbOpenAndStartStream(const std::atomic<bool>& abort, const uint32_t timeoutMs) {
  if (!usbStart()) return false;

  const unsigned long t0 = millis();
  while (!abort.load() && millis() - t0 < timeoutMs) {
    if (usbState() == OutputState::Ready) break;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  if (abort.load()) return false;
  if (usbState() != OutputState::Ready) {
    std::snprintf(usbError_, sizeof(usbError_), "Không thấy tai nghe USB-C (cần DAC UAC)");
    return false;
  }

  DevLock lock;
  if (!g_usb.uac) {
    std::snprintf(usbError_, sizeof(usbError_), "Tai nghe USB-C vừa ngắt kết nối");
    return false;
  }

  const uint32_t rate = g_usb.targetRate ? g_usb.targetRate : 48000;
  if (!g_usb.started.load() || g_usb.activeRate != rate) {
    if (g_usb.started.load()) {
      uac_host_device_stop(g_usb.uac);
      g_usb.started = false;
    }
    uac_host_stream_config_t cfg = {};
    cfg.channels = g_usb.channels;
    cfg.bit_resolution = g_usb.bits;
    cfg.sample_freq = rate;
    cfg.flags = FLAG_STREAM_SUSPEND_AFTER_START;
    const esp_err_t err = uac_host_device_start(g_usb.uac, &cfg);
    if (err != ESP_OK) {
      std::snprintf(usbError_, sizeof(usbError_), "Lỗi mở luồng %lu Hz: %s", static_cast<unsigned long>(rate),
                    esp_err_to_name(err));
      return false;
    }
    if (g_usb.hasMute) uac_host_device_set_mute(g_usb.uac, false);
    const int vol = volume_.load();
    if (g_usb.hasVolume) {
      uac_host_device_set_volume(g_usb.uac, static_cast<uint8_t>(vol));
      g_usb.volumeApplied = vol;
    }
    g_usb.started = true;
    g_usb.suspended = true;
    g_usb.activeRate = rate;
  }

  if (g_usb.suspended.load()) {
    const esp_err_t err = uac_host_device_resume(g_usb.uac);
    if (err != ESP_OK) {
      std::snprintf(usbError_, sizeof(usbError_), "Lỗi phát USB: %s", esp_err_to_name(err));
      return false;
    }
    g_usb.suspended = false;
  }

  usbStreamRate_.store(g_usb.activeRate);
  running_ = true;
  usbError_[0] = '\0';
  return true;
}

FeedStep Output::usbFeedOnce() {
  if (!running_.load()) return FeedStep::Idle;
  if (!g_usb.started.load() || g_usb.suspended.load()) return FeedStep::Inactive;

  usbFeederBusy_ = true;
  if (feedHeldFrames_ == 0) {
    const uint32_t availFrames = ring_.available() / 4u;
    if (availFrames == 0) {
      usbFeederBusy_ = false;
      return FeedStep::Dry;
    }
    const uint32_t take = std::min<uint32_t>(availFrames, kFeedFrames);
    ring_.read(feedBuf_, take * 4u);
    feedHeldFrames_ = take;
  }

  static uint8_t dev[kFeedFrames * 2 * 4];
  const uint32_t len = toDevice(feedBuf_, feedHeldFrames_, dev, volume_.load());

  esp_err_t err = ESP_ERR_INVALID_STATE;
  {
    DevLock lock;
    if (g_usb.uac && g_usb.started.load() && !g_usb.suspended.load()) {
      err = uac_host_device_write(g_usb.uac, dev, len, 0);
    }
  }
  usbFeederBusy_ = false;

  if (err == ESP_OK) {
    feedHeldFrames_ = 0;
    return FeedStep::Sent;
  }
  if (err == ESP_ERR_INVALID_STATE || err == ESP_ERR_INVALID_ARG) return FeedStep::Inactive;
  return FeedStep::Full;
}

void Output::usbDrain(const std::atomic<bool>& abort) {
  const unsigned long t0 = millis();
  while (!abort.load() && running_.load() && millis() - t0 < 2500) {
    if (ring_.available() == 0 && feedHeldFrames_ == 0 && usbQueuedMs() == 0) break;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  running_ = false;
  DevLock lock;
  if (g_usb.uac && g_usb.started.load() && !g_usb.suspended.load()) {
    uac_host_device_suspend(g_usb.uac);
    g_usb.suspended = true;
  }
}

void Output::usbFlushAndStop() {
  running_ = false;
  for (int i = 0; i < 100 && usbFeederBusy_.load(); i++) vTaskDelay(pdMS_TO_TICKS(2));
  ring_.clear();
  feedHeldFrames_ = 0;
  DevLock lock;
  if (g_usb.uac && g_usb.started.load() && !g_usb.suspended.load()) {
    uac_host_device_suspend(g_usb.uac);
    g_usb.suspended = true;
  }
}

}  // namespace audio

#endif  // CROSSFADE_AUDIO && CROSSFADE_AUDIO_USB && CROSSFADE_AUDIO_WIRED
