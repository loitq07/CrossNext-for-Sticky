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
    rowLabels_[0] = "1. Kho từ điển & danh mục dropdown trên App Store";
    rowSubtitles_[0] = "Chọn danh mục Từ điển tải Anh-Việt, Việt-Anh & 24 bộ đa ngôn ngữ qua Wi-Fi";

    rowLabels_[1] = "2. Cài đặt nhanh không cần máy tính";
    rowSubtitles_[1] = "Tự xác thực SHA-256, vào Cài đặt > Đọc sách để chọn từ điển vừa tải";

    rowLabels_[2] = "3. Nút Tải tất cả & bộ 50 icon riêng (v2.0.12)";
    rowSubtitles_[2] = "Tải hàng loạt game/app/tài nguyên, hiển thị icon riêng trên Shelf & Store";

    rowLabels_[3] = "4. Nhiệt độ & độ ẩm SHT40 trong Quick Settings";
    rowSubtitles_[3] = "Hiển thị trực tiếp thông số °C · % ở góc dưới bảng Quick Settings";

    rowLabels_[4] = "5. Cập nhật module sau nâng cấp";
    rowSubtitles_[4] = "Vào Home hoặc App Store bấm Tải tất cả để đồng bộ ứng dụng qua Wi-Fi";

    rowLabels_[5] = "Đóng & tiếp tục sử dụng";
    rowSubtitles_[5] = "Chạm hoặc bấm Confirm để vào trang chủ";
  } else {
    rowLabels_[0] = "1. Dictionary Store & Category dropdown in App Store";
    rowSubtitles_[0] = "Clean category dropdown with 26 dictionaries (EN-VI, VI-EN & global pairs)";

    rowLabels_[1] = "2. Easy setup without a computer";
    rowSubtitles_[1] = "SHA-256 verified installs; enable in Settings > Reader > Define / Translate";

    rowLabels_[2] = "3. Download All & 50 unique icons (v2.0.12)";
    rowSubtitles_[2] = "Batch download games/apps & full bespoke icons across Shelf & App Store";

    rowLabels_[3] = "4. SHT40 climate readout in Quick Settings";
    rowSubtitles_[3] = "Live temperature & humidity shown in Quick Settings footer";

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
