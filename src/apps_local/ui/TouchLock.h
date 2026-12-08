#pragma once

#include <BoardConfig.h>

#include <cstdint>

// Touchscreen lock ("No Touch"): while locked every touch is ignored and only
// the physical keys work. A board can offer the lock only if a physical key can
// lift it again -- otherwise locking the screen would leave no way back.
//   * Boards with a capacitive Home key: the Home-button "toggle touchscreen"
//     action unlocks.
//   * Sticky has no Home key but has two side keys (Up/Down): holding both
//     together for ComboHoldMs toggles the lock.
namespace touchlock {

inline bool usesSideCombo() { return !BoardConfig::hasHomeKey() && BoardConfig::isSticky(); }
inline bool supported() { return BoardConfig::hasHomeKey() || usesSideCombo(); }

inline constexpr uint32_t ComboHoldMs = 1000;

// Up+Down held together. Fires once per hold; both keys must be released
// before the next hold can fire again.
class SideCombo {
 public:
  bool update(bool bothHeld, uint32_t now) {
    if (!bothHeld) {
      state = State::Idle;
      return false;
    }
    if (state == State::Idle) {
      started = now;
      state = State::Waiting;
    }
    if (state == State::Waiting && uint32_t(now - started) >= ComboHoldMs) {
      state = State::Fired;
      return true;
    }
    return false;
  }
  bool active() const { return state != State::Idle; }

 private:
  enum class State : uint8_t { Idle, Waiting, Fired };
  State state = State::Idle;
  uint32_t started = 0;
};

}  // namespace touchlock
