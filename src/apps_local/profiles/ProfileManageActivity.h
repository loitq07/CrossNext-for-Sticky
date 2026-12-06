#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ProfileCore.h"
#include "activities/UiListActivity.h"
#include "apps_local/ui/PixelMenu.h"
#include "components/OptionPopup.h"

class ProfileManageActivity final : public UiListActivity {
 public:
  ProfileManageActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void render(RenderLock&& lock) override;

 private:
  OptionPopup optionPopup_;
  std::vector<profiles::ProfileEntry> profiles_;
  std::vector<std::string> rowValues_;
  std::vector<freeink::ui::ListItem> rowItems_;
  pixelui::RowSource rows_;

  int listCount() const override;
  const char* headerTitle() const override;
  bool handleCustomInput() override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;

  void rebuildRows();
  void openProfileActions(const profiles::ProfileEntry& entry);
  void withVerifiedPin(const profiles::ProfileEntry& entry, std::function<void()> onVerified);
  void startCreateProfile();
  void startRenameProfile(const std::string& id, const std::string& currentName);
  void startSetPin(const std::string& id, const std::string& profileName);
  void confirmDeleteProfile(const std::string& id, const std::string& profileName);
};
