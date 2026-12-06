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
// falls back to Vietnamese literals when the saved language is VI and no pack
// is loaded yet. When any pack is active (or language is EN), use I18n keys.
bool isViFallback() {
  return !I18N.hasLanguagePack() && SETTINGS.language == static_cast<uint8_t>(Language::VI);
}
}  // namespace

WhatsNewActivity::WhatsNewActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("WhatsNew", renderer, mappedInput, false, true) {}

const char* WhatsNewActivity::headerTitle() const {
  return headerTitle_.c_str();
}

void WhatsNewActivity::onEnter() {
  UiListActivity::onEnter();
  const bool viFallback = isViFallback();
  char titleBuf[64];
  snprintf(titleBuf, sizeof(titleBuf), viFallback ? "Có gì mới (v%s)" : tr(STR_WHATS_NEW_TITLE_FORMAT),
           CROSSPOINT_VERSION);
  headerTitle_ = titleBuf;

  if (viFallback) {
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
    rowLabels_[0] = tr(STR_WHATS_NEW_ITEM_1);
    rowSubtitles_[0] = tr(STR_WHATS_NEW_SUB_1);

    rowLabels_[1] = tr(STR_WHATS_NEW_ITEM_2);
    rowSubtitles_[1] = tr(STR_WHATS_NEW_SUB_2);

    rowLabels_[2] = tr(STR_WHATS_NEW_ITEM_3);
    rowSubtitles_[2] = tr(STR_WHATS_NEW_SUB_3);

    rowLabels_[3] = tr(STR_WHATS_NEW_ITEM_4);
    rowSubtitles_[3] = tr(STR_WHATS_NEW_SUB_4);

    rowLabels_[4] = tr(STR_WHATS_NEW_ITEM_5);
    rowSubtitles_[4] = tr(STR_WHATS_NEW_SUB_5);

    rowLabels_[5] = tr(STR_WHATS_NEW_ITEM_6);
    rowSubtitles_[5] = tr(STR_WHATS_NEW_SUB_6);
  }

  for (int i = 0; i < ITEM_COUNT; i++) {
    rowItems_[i].label = rowLabels_[i].c_str();
    rowItems_[i].subtitle = rowSubtitles_[i].c_str();
    rowItems_[i].actionValue = static_cast<int16_t>(i);
    rowItems_[i].labelBold = (i == ITEM_COUNT - 1);
  }
}

void WhatsNewActivity::buildScreen(UiScreen& screen) {
  pixelui::FontScope fonts(uiTarget, renderer, isViFallback() || I18N.getLanguage() != Language::EN);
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
