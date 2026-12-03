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
    rowLabels_[0] = "1. Chống mờ màn hình khi để không";
    rowSubtitles_[0] = "Tự hạ nguồn cao áp SSD2677/SSD1677 sau 1,5s rảnh, giữ chữ & header luôn nét";

    rowLabels_[1] = "2. Giảm ghosting rõ rệt ở header & UI";
    rowSubtitles_[1] = "Tự làm tươi sạch định kỳ ở Home, Quick Settings và các màn hình danh sách";

    rowLabels_[2] = "3. Kho 54 từ điển (21 ngôn ngữ) (v2.0.14)";
    rowSubtitles_[2] = "Thêm Ả Rập, Hàn, Pháp, Đức, Nhật, Trung, Thái... lọc nhanh theo Ngôn ngữ";

    rowLabels_[3] = "4. App Store dropdown, Tải tất cả & SHT40";
    rowSubtitles_[3] = "Danh mục gọn gàng, 50 icon riêng & nhiệt độ/độ ẩm ở Quick Settings";

    rowLabels_[4] = "5. Cập nhật module sau nâng cấp";
    rowSubtitles_[4] = "Vào Home hoặc App Store bấm Tải tất cả để đồng bộ ứng dụng qua Wi-Fi";

    rowLabels_[5] = "Đóng & tiếp tục sử dụng";
    rowSubtitles_[5] = "Chạm hoặc bấm Confirm để vào trang chủ";
  } else {
    rowLabels_[0] = "1. Fix screen fading while idle";
    rowSubtitles_[0] = "Power down SSD2677/SSD1677 analog rails after 1.5s idle to keep ink crisp";

    rowLabels_[1] = "2. Reduce header & menu ghosting";
    rowSubtitles_[1] = "Periodic clean refreshes on Home, Quick Settings, and list screens";

    rowLabels_[2] = "3. 54 Dictionaries (21 languages) (v2.0.14)";
    rowSubtitles_[2] = "Added Arabic, Korean, French, German, Japanese, Chinese, Thai... with filter";

    rowLabels_[3] = "4. App Store dropdown, Download All & SHT40";
    rowSubtitles_[3] = "Category dropdown, 50 unique icons & live climate readout in Quick Settings";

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
