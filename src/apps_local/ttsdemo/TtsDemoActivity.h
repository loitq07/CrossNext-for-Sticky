#pragma once

// DEMO: a screen to try eSpeak NG text-to-speech through the buzzer.

#include <memory>
#include <string>

#include "../../activities/Activity.h"

class TtsDemoActivity final : public Activity {
 public:
  TtsDemoActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  ~TtsDemoActivity() override;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  bool allowsEdgeBack() const override { return true; }
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  // Keeps the CPU at full speed and the device awake while speech plays.
  bool skipLoopDelay() override;
  bool preventAutoSleep() override;

 private:
  enum Button : int { SayVi = 0, SayEn, SayFile, Stop, VolDown, VolUp, RateDown, RateUp, Count };
  struct Rect {
    int x, y, w, h;
  };
  Rect button(int id) const;
  void press(int id);
  void sayFile();
  void leave();

  GfxRenderer::Orientation savedOrientation_ = GfxRenderer::Portrait;
  uint32_t seenChanges_ = 0;
  std::string note_;
  bool fullRefresh_ = true;
};
