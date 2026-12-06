#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "activities/Activity.h"
#include "components/UiAppHost.h"

class PinEntryActivity final : public Activity, protected UiAppHost {
 public:
  enum class Mode : uint8_t { Verify, Create };

  PinEntryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, Mode mode, std::string profileName,
                   std::string targetProfileId = "");

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool preventAutoSleep() override { return mode_ == Mode::Create; }
  bool allowsRemoteControl() const override { return false; }
  std::optional<uint32_t> nextLoopWakeDelayMs(uint32_t) const override;

 private:
  static constexpr freeink::ui::ActionId ACTION_KEY = 1;
  static constexpr int kKeyClear = 10;
  static constexpr int kKeyDel = 11;

  Mode mode_;
  std::string profileName_;
  std::string targetProfileId_;
  std::string entered_;
  std::string firstPin_;
  std::string errorMsg_;
  int step_ = 0;  // 0 = first entry, 1 = confirm (Mode::Create only)
  int focusIndex_ = 4;  // default to '5' in 3x4 grid
  bool buttonFocus_ = false;
  int failedAttempts_ = 0;
  unsigned long cooldownUntilMs_ = 0;
  int lastCooldownSec_ = -1;

  static void screenTrampoline(UiScreen& screen, void* user);
  static void keyActionTrampoline(const freeink::ui::ActionEvent& event, void* user);
  void buildScreen(UiScreen& screen);
  void handleKey(int value);
  void submitCompletePin();
  void cancelEntry();
  bool inCooldown() const;
  int cooldownSecondsLeft() const;
};
