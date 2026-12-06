#include "PowerMenuActivity.h"

#include <I18n.h>

#include "../profiles/ProfileManager.h"
#include "../ui/PixelMenuTheme.h"
#include "PowerMenuScreen.h"
namespace powermenu {
namespace {
Action pending = Action::None;
}
void request(Action action) { pending = action; }
Action take() {
  const auto result = pending;
  pending = Action::None;
  return result;
}
}  // namespace powermenu
int PowerMenuActivity::rowCount() const {
  const auto& mgr = profiles::Manager::getInstance();
  return (mgr.hasMultipleProfiles() || mgr.activeProfile().hasPin()) ? 4 : 3;
}
const char* PowerMenuActivity::headerTitle() const { return tr(STR_POWER_MENU); }
void PowerMenuActivity::buildScreen(UiScreen& s) {
  pixelui::FontScope fonts(uiTarget, renderer, I18N.getLanguage() != Language::EN);
  const int count = rowCount();
  powermenu::rows(items, count);
  freeink::ui::ListProps p;
  p.items = items;
  p.count = static_cast<uint16_t>(count);
  p.action = ACTION_ROW;
  powermenu::place(s, p, count);
  syncListViewport(s, p);
  powermenu::style(p);
  rows.bind(p, s.target(), s.body());
  powermenu::draw(s, p);
}
void PowerMenuActivity::activateIndex(int n) {
  if (n < 0 || n >= rowCount()) return;
  chosen = static_cast<powermenu::Action>(n + 1);
  finish();
}
void PowerMenuActivity::onExit() {
  powermenu::pending = chosen;
  UiListActivity::onExit();
}
