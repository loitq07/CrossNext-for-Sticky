#pragma once

// TTS app using eSpeak NG + USB-C UAC DAC (where wired) / Bluetooth LE Audio.

#include <memory>
#include <string>

#include "../../activities/Activity.h"
#include "audio/AudioOutput.h"
#include "audio/LeAudioLink.h"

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
  bool skipLoopDelay() override;
  bool preventAutoSleep() override;

 private:
  enum class View : uint8_t { Main, Devices };
  enum Button : int {
    SwitchRoute = 0,
    ChooseDev,
    ConnAction,
    ForgetDev,
    SayVi,
    SayEn,
    SayFile,
    Stop,
    VolDown,
    VolUp,
    RateDown,
    RateUp,
    Count
  };
  struct Rect {
    int x, y, w, h;
  };
  static constexpr int kMaxDevices = 8;

  Rect contentArea() const;
  Rect button(int id) const;
  Rect deviceRowRect(int index) const;
  Rect searchAgainRect() const;

  void press(int id);
  void sayFile();
  void openDevices();
  void refreshDevices();
  void leave();

  GfxRenderer::Orientation savedOrientation_ = GfxRenderer::Portrait;
  View view_ = View::Main;
  uint32_t seenTtsChanges_ = 0;
  uint32_t seenLinkVersion_ = 0xFFFFFFFFu;
  int seenVolume_ = -1;
  audio::OutputState seenUsbState_ = audio::OutputState::Off;
  bool seenUsbStarted_ = false;
  std::string note_;
  bool fullRefresh_ = true;

  audio::LeDevice devices_[kMaxDevices] = {};
  int deviceCount_ = 0;
  bool discovering_ = false;
  bool searched_ = false;
  bool sawDiscovering_ = false;
  unsigned long discoverStartedAt_ = 0;
  unsigned long lastPollMs_ = 0;
  unsigned long lastScanRepaintMs_ = 0;
};
