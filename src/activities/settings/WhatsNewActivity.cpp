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
    rowLabels_[0] = "1. Sửa Power Off riêng với Sleep";
    rowSubtitles_[0] = "Hiện màn hình Power off riêng, chống kẹt nút & không giữ màn Sleep/Quick Resume";

    rowLabels_[1] = "2. Menu cập nhật ngay & tự gỡ app đã xóa";
    rowSubtitles_[1] = "Home & Quick Settings lọc app đã xóa, không bị khóa lưu khi đổi thứ tự";

    rowLabels_[2] = "3. Wi-Fi & QR thật cho Kitchen Recipes / Picker";
    rowSubtitles_[2] = "Hỗ trợ Wi-Fi nhà (toybox.local), Wi-Fi riêng TOYBOX & lấy công thức từ link";

    rowLabels_[3] = "4. Tạo User RxNudge & chọn BLE MicroNotes";
    rowSubtitles_[3] = "Thêm nút + tạo hồ sơ RxNudge mới & quét/kết nối bàn phím BLE trong MicroNotes";

    rowLabels_[4] = "5. Cập nhật module sau nâng cấp";
    rowSubtitles_[4] = "Vào Home hoặc App Store bấm Tải tất cả để đồng bộ ứng dụng qua Wi-Fi";

    rowLabels_[5] = "Đóng & tiếp tục sử dụng";
    rowSubtitles_[5] = "Chạm hoặc bấm Confirm để vào trang chủ";
  } else {
    rowLabels_[0] = "1. Dedicated Power Off vs Sleep";
    rowSubtitles_[0] = "Shows Power off screen, debounces button release & skips Sleep/Quick Resume";

    rowLabels_[1] = "2. Live menu updates & deleted app pruning";
    rowSubtitles_[1] = "Removes deleted apps from Home/Quick Settings & fixes menu save lock";

    rowLabels_[2] = "3. Real Wi-Fi & QR in Kitchen Recipes & Picker";
    rowSubtitles_[2] = "Connects over home Wi-Fi (toybox.local) or TOYBOX AP with scannable QR";

    rowLabels_[3] = "4. RxNudge +User & MicroNotes BLE picker";
    rowSubtitles_[3] = "Added + button for new RxNudge profiles & inline BLE keyboard picker";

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
