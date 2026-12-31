#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace edgelight {
enum class Action : uint8_t { None, Brightness, Warmth };
struct Event {
  Action action = Action::None;
  int8_t step = 0;
};

// Returns Action::None if (x, y) is outside the left/right edge drag bands
// or falls inside the top/bottom bands reserved for Quick Settings / Menu / Home.
inline Action edgeActionAt(const int x, const int y, const int width, const int height, const int leftInset,
                           const int rightInset, const uint8_t left, const uint8_t right) {
  if (width <= 0 || height <= 0 || x < 0 || x >= width || y < 0 || y >= height) return Action::None;
  const int vertGuard = std::max(24, height * 8 / 100);
  if (y < vertGuard || y >= height - vertGuard) return Action::None;
  const int band = std::max(36, width * 8 / 100);
  const int leftLimit = std::max(0, leftInset) + band;
  const int rightStart = width - std::max(0, rightInset) - band;
  unsigned action = 0;
  if (x < leftLimit) {
    action = left;
  } else if (x >= rightStart) {
    action = right;
  }
  if (!action || action > static_cast<unsigned>(Action::Warmth)) return Action::None;
  return static_cast<Action>(action);
}

inline int pixelsPerPercent(const int height) { return std::max(3, height / 150); }

// Quick-flick fallback when a swipe finishes before live-drag tracking engages.
inline Event classify(const int sx, const int sy, const int ex, const int ey, const int width, const int height,
                      const int leftInset, const int rightInset, const uint8_t left, const uint8_t right) {
  const Action action = edgeActionAt(sx, sy, width, height, leftInset, rightInset, left, right);
  if (action == Action::None) return {};
  const int dy = sy - ey;
  if (std::abs(dy) < 28 || std::abs(dy) <= std::abs(ex - sx) * 2) return {};
  const int pxPerPct = pixelsPerPercent(height);
  const int rawStep = std::max(5, std::abs(dy) / pxPerPct);
  const int step = std::min(50, rawStep) * (dy > 0 ? 1 : -1);
  return {action, static_cast<int8_t>(step)};
}
}  // namespace edgelight
