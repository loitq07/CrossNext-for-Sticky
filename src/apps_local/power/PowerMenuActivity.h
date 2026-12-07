#pragma once

#include <vector>

#include "../../activities/Activity.h"
#include "../../components/UiAppHost.h"
#include "../../util/ButtonNavigator.h"
#include "../profiles/ProfileCore.h"
#include "../ui/ProfileCardGrid.h"

namespace powermenu {
enum class Action : uint8_t { None, Sleep, Off, Restart, SwitchProfile };
Action take();
void request(Action action);
}  // namespace powermenu

class PowerMenuActivity final : public Activity, private UiAppHost {
 public:
  PowerMenuActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&& lock) override;
  bool allowsRemoteControl() const override { return true; }

 private:
  powermenu::Action chosen = powermenu::Action::None;
  std::vector<profiles::ProfileEntry> profiles_;
  std::vector<profileui::TileInfo> profileTiles_;
  ButtonNavigator buttonNavigator;
  int focusIndex = 0;
  bool buttonFocus = false;
  bool firstPaintDone = false;

  static void screenTrampoline(UiScreen& screen, void* user);
  static void profileActionTrampoline(const freeink::ui::ActionEvent& event, void* user);
  static void manageActionTrampoline(const freeink::ui::ActionEvent& event, void* user);
  static void powerActionTrampoline(const freeink::ui::ActionEvent& event, void* user);

  void reloadProfiles();
  int totalFocusItems() const;
  void moveFocus(int delta);
  void activateFocus(int index);
  void activateProfileIndex(int index);
  void openManageProfiles();
  void buildScreen(UiScreen& screen);
};
