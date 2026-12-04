#include "WhatsNewActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "MappedInputManager.h"
#include "apps_local/ui/PixelMenuTheme.h"
#include "components/UITheme.h"

namespace fui = freeink::ui;

namespace {
// What's New opens on the first boot after an update, before the App Store has
// fetched the Vietnamese pack (English is the only built-in language), so it
// also follows the saved language. Its strings are literals, not pack text.
bool isViText() {
  return I18N.getLanguage() == Language::VI ||
         (!I18N.hasLanguagePack() && SETTINGS.language == static_cast<uint8_t>(Language::VI));
}
}  // namespace

WhatsNewActivity::WhatsNewActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("WhatsNew", renderer, mappedInput, false, true) {}

const char* WhatsNewActivity::headerTitle() const {
  return isViText() ? "Có gì mới (v" CROSSPOINT_VERSION ")" : "What's New (v" CROSSPOINT_VERSION ")";
}

void WhatsNewActivity::onEnter() {
  UiListActivity::onEnter();
  const bool isVi = isViText();

  if (isVi) {
    rowLabels_[0] = "1. Đồng bộ CDS toàn bộ game";
    rowSubtitles_[0] = "Header sáng/tối, pin/Wi-Fi/giờ & bo góc chuẩn cho Native và 23 game Pocket Play";

    rowLabels_[1] = "2. Tiếng Việt cho Toybox & Sticky Lotus";
    rowSubtitles_[1] = "Blackjack, Memory, Hi-Lo, Codebreaker, Hanoi và Sticky Lotus hỗ trợ tiếng Việt";

    rowLabels_[2] = "3. Sửa Castle Duel, Wavelength & anti-ghost";
    rowSubtitles_[2] = "Khớp header 72px, sửa tương phản nút & tự làm tươi HALF_REFRESH định kỳ";

    rowLabels_[3] = "4. Chống mờ màn hình & giảm ghosting (v2.0.15)";
    rowSubtitles_[3] = "Hạ nguồn cao áp SSD2677/SSD1677 sau 1,5s rảnh, làm tươi sạch ở Home/UI";

    rowLabels_[4] = "5. Cập nhật module sau nâng cấp";
    rowSubtitles_[4] = "Vào Home hoặc App Store bấm Tải tất cả để đồng bộ ứng dụng qua Wi-Fi";

    rowLabels_[5] = "Đóng & tiếp tục sử dụng";
    rowSubtitles_[5] = "Chạm hoặc bấm Confirm để vào trang chủ";
  } else {
    rowLabels_[0] = "1. CrossDesign System sync for all games";
    rowSubtitles_[0] = "Light/dark CDS header, status icons & corners across Native and 23 Pocket Play games";

    rowLabels_[1] = "2. Toybox & Sticky Lotus in Vietnamese";
    rowSubtitles_[1] = "Blackjack, Memory, Hi-Lo, Codebreaker, Hanoi & Sticky Lotus support Vietnamese";

    rowLabels_[2] = "3. Castle Duel, Wavelength & anti-ghosting";
    rowSubtitles_[2] = "Fixed 72px header clearance, button contrast & periodic HALF_REFRESH in games";

    rowLabels_[3] = "4. Idle power-off & UI anti-ghosting (v2.0.15)";
    rowSubtitles_[3] = "Power down SSD2677/SSD1677 analog rails after 1.5s idle, clean Home/UI refresh";

    rowLabels_[4] = "5. Sync modules after OTA update";
    rowSubtitles_[4] = "Open Home/App Store and tap Download all to fetch matching modules over Wi-Fi";

    rowLabels_[5] = "Done & continue";
    rowSubtitles_[5] = "Tap or press Confirm to enter Home screen";
  }

  for (int i = 0; i < ITEM_COUNT; i++) {
    rowItems_[i].label = rowLabels_[i].c_str();
    rowItems_[i].subtitle = rowSubtitles_[i].c_str();
    rowItems_[i].actionValue = static_cast<int16_t>(i);
    rowItems_[i].labelBold = (i == ITEM_COUNT - 1);
  }
}

void WhatsNewActivity::buildScreen(UiScreen& screen) {
  pixelui::FontScope fonts(uiTarget, renderer, isViText() || I18N.getLanguage() != Language::EN);
  useCompactSettingsRows();
  const auto& metrics = UITheme::getInstance().getMetrics();
  pixelui::begin(screen, mappedInput.hasTouch() ? 0 : metrics.buttonHintsHeight);

  fui::ListProps props;
  props.items = rowItems_;
  props.count = ITEM_COUNT;
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  props.valueInset = 8;
  props.labelText = screen.theme().smallText;
  props.labelText.maxLines = 1;
  syncListViewport(screen, props);
  pixelui::list(screen, props);
}

void WhatsNewActivity::activateIndex(int) {
  dismiss();
}

void WhatsNewActivity::onBackButton() {
  dismiss();
}

void WhatsNewActivity::dismiss() {
  APP_STATE.lastSeenVersion = CROSSPOINT_VERSION;
  APP_STATE.saveToFile();
  finish();
}
