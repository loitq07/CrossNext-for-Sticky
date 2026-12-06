#pragma once
#include "../../activities/UiListActivity.h"
#include "../ui/PixelMenu.h"
namespace powermenu {
enum class Action : uint8_t { None, Sleep, Off, Restart, SwitchProfile };
Action take();
void request(Action action);
}  // namespace powermenu
class PowerMenuActivity final : public UiListActivity {
 public:
  PowerMenuActivity(GfxRenderer& r, MappedInputManager& i) : UiListActivity("PowerMenu", r, i, false, true) {}
  void onExit() override;

 private:
  powermenu::Action chosen = powermenu::Action::None;
  freeink::ui::ListItem items[4]{};
  pixelui::RowSource rows;
  int rowCount() const;
  int listCount() const override { return rowCount(); }
  const char* headerTitle() const override;
  void buildScreen(UiScreen&) override;
  void activateIndex(int n) override;
};
