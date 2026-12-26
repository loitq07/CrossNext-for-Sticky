#include "AudioConfig.h"

#if CROSSFADE_AUDIO

#include "AudioEngine.h"

#include <esp_heap_caps.h>

#include <cstdlib>
#include <cstring>

namespace audio {

void* allocate(const size_t bytes) {
  void* p = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : std::malloc(bytes);
}

void release(void* ptr) { std::free(ptr); }

void RingBuffer::init(uint8_t* mem, uint32_t capacity) {
  mem_ = mem;
  cap_ = capacity;
  head_.store(0, std::memory_order_relaxed);
  tail_.store(0, std::memory_order_relaxed);
}

void RingBuffer::clear() {
  head_.store(0, std::memory_order_relaxed);
  tail_.store(0, std::memory_order_relaxed);
}

uint32_t RingBuffer::available() const {
  const uint32_t h = head_.load(std::memory_order_acquire), t = tail_.load(std::memory_order_acquire);
  return h >= t ? h - t : h + 2 * cap_ - t;
}

uint32_t RingBuffer::space() const { return cap_ - available(); }

uint32_t RingBuffer::write(const void* data, uint32_t n) {
  if (!cap_) return 0;
  const uint32_t h = head_.load(std::memory_order_relaxed), t = tail_.load(std::memory_order_acquire);
  const uint32_t used = h >= t ? h - t : h + 2 * cap_ - t;
  uint32_t room = cap_ - used;
  if (n > room) n = room;
  if (!n) return 0;
  const uint32_t pos = h >= cap_ ? h - cap_ : h;
  const uint32_t first = cap_ - pos < n ? cap_ - pos : n;
  std::memcpy(mem_ + pos, data, first);
  if (n > first) std::memcpy(mem_, static_cast<const uint8_t*>(data) + first, n - first);
  uint32_t nh = h + n;
  if (nh >= 2 * cap_) nh -= 2 * cap_;
  head_.store(nh, std::memory_order_release);
  return n;
}

uint32_t RingBuffer::read(void* dst, uint32_t n) {
  if (!cap_) return 0;
  const uint32_t t = tail_.load(std::memory_order_relaxed), h = head_.load(std::memory_order_acquire);
  const uint32_t used = h >= t ? h - t : h + 2 * cap_ - t;
  if (n > used) n = used;
  if (!n) return 0;
  const uint32_t pos = t >= cap_ ? t - cap_ : t;
  const uint32_t first = cap_ - pos < n ? cap_ - pos : n;
  std::memcpy(dst, mem_ + pos, first);
  if (n > first) std::memcpy(static_cast<uint8_t*>(dst) + first, mem_, n - first);
  uint32_t nt = t + n;
  if (nt >= 2 * cap_) nt -= 2 * cap_;
  tail_.store(nt, std::memory_order_release);
  return n;
}

uint32_t RingBuffer::skip(uint32_t n) {
  if (!cap_) return 0;
  const uint32_t t = tail_.load(std::memory_order_relaxed), h = head_.load(std::memory_order_acquire);
  const uint32_t used = h >= t ? h - t : h + 2 * cap_ - t;
  if (n > used) n = used;
  if (!n) return 0;
  uint32_t nt = t + n;
  if (nt >= 2 * cap_) nt -= 2 * cap_;
  tail_.store(nt, std::memory_order_release);
  return n;
}

}  // namespace audio

#endif  // CROSSFADE_AUDIO
