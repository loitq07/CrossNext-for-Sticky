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
    rowLabels_[0] = "1. Sửa Auto-Sleep, Power Off & chống ghosting";
    rowSubtitles_[0] = "Auto-Sleep/Deep Sleep ổn định, Power Off nền sáng/theo hình nền & màn hình SSD2677 sạch hơn";

    rowLabels_[1] = "2. Kho 22 app mới, từ điển StarDict & biểu tượng mới";
    rowSubtitles_[1] = "Thêm ứng dụng Playground/PocketPlay, 54 từ điển đa ngữ & Tải tất cả module";

    rowLabels_[2] = "3. MicroNotes BLE, RxNudge & ToyBox Wi-Fi/QR";
    rowSubtitles_[2] = "Sửa quét bàn phím BLE MicroNotes, sửa/xóa User & thuốc RxNudge, công thức/picker QR";

    rowLabels_[3] = "4. Cảm biến SHT40, Quick Settings & đồng bộ CDS";
    rowSubtitles_[3] = "Nhiệt độ/độ ẩm trên Clock & Sleep, Quick Settings sửa trực tiếp & 28 game đồng bộ CDS";

    rowLabels_[4] = "5. Cập nhật module sau nâng cấp";
    rowSubtitles_[4] = "Vào Home hoặc App Store bấm Tải tất cả để đồng bộ ứng dụng qua Wi-Fi";

    rowLabels_[5] = "Đóng & tiếp tục sử dụng";
    rowSubtitles_[5] = "Chạm hoặc bấm Confirm để vào trang chủ";
  } else {
    rowLabels_[0] = "1. Auto-Sleep, Power Off & SSD2677 anti-ghosting";
    rowSubtitles_[0] = "Fixed sleep wake/idle drain, Power Off wallpaper/light default & cleaner EPUB refresh";

    rowLabels_[1] = "2. 22 new apps, 54 dictionaries & refreshed icons";
    rowSubtitles_[1] = "Playground & PocketPlay apps, StarDict App Store catalog & one-tap Download all";

    rowLabels_[2] = "3. MicroNotes BLE, RxNudge & ToyBox Wi-Fi/QR";
    rowSubtitles_[2] = "Fixed BLE scan while BT is on, full RxNudge user/med editing & QR recipes/picker";

    rowLabels_[3] = "4. SHT40 climate, Quick Settings & CDS game sync";
    rowSubtitles_[3] = "Clock & sleep temp/humidity, live menu reorder & 28 games unified on CrossDesign";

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
