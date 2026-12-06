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
    rowLabels_[0] = "1. BookOrbit: đồng bộ tiến độ đọc tự động";
    rowSubtitles_[0] = "Đồng bộ khi ngủ/thức, xem trước trên màn ngủ & duyệt catalog BookOrbit";

    rowLabels_[1] = "2. Popup tra từ điển & giao diện Quotes mới";
    rowSubtitles_[1] = "Tra từ trực tiếp trên trang đọc, Quotes mới & đặt lại thống kê sách";

    rowLabels_[2] = "3. EPUB nhanh hơn, cỡ chữ 22pt & tăng tốc Home";
    rowSubtitles_[2] = "Font vector 22pt, nhớ sách không bìa & sửa đồng hồ 12h/24h Quick Settings";

    rowLabels_[3] = "4. Cử chỉ nút Home & Book Preparer 2.0.7";
    rowSubtitles_[3] = "Tùy chọn độ trễ nút Home (None/100ms/200ms) & cập nhật Book Preparer";

    rowLabels_[4] = "5. Cập nhật module sau nâng cấp";
    rowSubtitles_[4] = "Vào Home hoặc App Store bấm Tải tất cả để đồng bộ ứng dụng qua Wi-Fi";

    rowLabels_[5] = "Đóng & tiếp tục sử dụng";
    rowSubtitles_[5] = "Chạm hoặc bấm Confirm để vào trang chủ";
  } else {
    rowLabels_[0] = "1. BookOrbit reading sync & remote catalog";
    rowSubtitles_[0] = "Auto sync on sleep/wake with sleep preview & BookOrbit catalog browsing";

    rowLabels_[1] = "2. Inline dictionary popup & Quotes redesign";
    rowSubtitles_[1] = "Compact word lookup overlay on page, redesigned Quotes & reset book stats";

    rowLabels_[2] = "3. Faster EPUB reader, 22pt font & Home covers";
    rowSubtitles_[2] = "22pt vector font, faster missing-cover grid & 12h/24h Quick Settings clock fix";

    rowLabels_[3] = "4. Home button gestures & Book Preparer 2.0.7";
    rowSubtitles_[3] = "Home timing presets (None/100ms/200ms) & updated desktop preparer";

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
