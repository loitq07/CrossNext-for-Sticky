#pragma once

#include <string>

#include "activities/Activity.h"
#include "apps_local/ui/PagedText.h"
#include "components/UiAppHost.h"
#include "util/ButtonNavigator.h"

class OtaWhatsNewActivity final : public Activity, protected UiAppHost {
 public:
  OtaWhatsNewActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string targetVersion,
                      bool includePrereleases);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool preventAutoSleep() override { return loading; }

 private:
  static void buildScreen(UiScreen& screen, void* context);
  static void actionTrampoline(const freeink::ui::ActionEvent& event, void* context);

  void loadChangelog();
  void turnPage(int delta);
  void dismiss(bool startUpdate);

  std::string targetVersion;
  bool includePrereleases;
  bool loading = true;
  std::string bodyText;
  std::string headerSubtitle;
  int currentPage = 0;
  int totalPages = 1;
  pagedtext::Work pageWork{};
  ButtonNavigator buttonNavigator;
};
