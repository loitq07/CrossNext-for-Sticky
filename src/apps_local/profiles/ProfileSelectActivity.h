#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ProfileCore.h"
#include "activities/UiListActivity.h"
#include "apps_local/ui/PixelMenu.h"

class ProfileSelectActivity final : public UiListActivity {
 public:
  enum class Mode : uint8_t { BootGate, WakeGate, Switch };

  ProfileSelectActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, Mode mode,
                        std::function<void()> onUnlockedSameProfile = nullptr);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&& lock) override;
  bool allowsRemoteControl() const override { return mode_ == Mode::Switch; }
  bool allowsEdgeBack() const override { return mode_ == Mode::Switch; }

 private:
  Mode mode_;
  std::function<void()> onUnlockedSameProfile_;
  std::vector<profiles::ProfileEntry> profiles_;
  std::vector<std::string> rowValues_;
  std::vector<freeink::ui::ListItem> rowItems_;
  pixelui::RowSource rows_;
  bool autoPromptPending_ = false;
  bool showManageRow_ = false;

  int listCount() const override;
  const char* headerTitle() const override;
  void drawChrome() override;
  void drawFooter() override;
  void onBackButton() override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;

  void rebuildRows();
  void promptPinForProfile(const profiles::ProfileEntry& entry);
  void completeUnlockFor(const std::string& profileId);
};
