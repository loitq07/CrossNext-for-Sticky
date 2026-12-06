#include "AppStoreActivity.h"

#include <FreeInkUIIcon.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>
#include <algorithm>
#include <cstdio>
#include <cstring>

#include "../Shelf.h"
#include "../home/HomeMenuIntegration.h"
#include "../tools/QuickMenuStore.h"
#include "../../HapticFeedback.h"
#include "../../activities/DynamicAppActivity.h"
#include "../../activities/network/WifiSelectionActivity.h"
#include "../../components/UITheme.h"
#include "../../network/HttpDownloader.h"
#include "../ui/ExtraIcons.h"
#include "../ui/NavigationIcons.h"
#include "../ui/PixelMenuTheme.h"
#include "../ui/SettingsMenuStyle.h"
#include "../ui/ToyboxFonts.h"
#include "../modules/NativeModule.h"
#include "../i18n/UiLanguage.h"
#include "../../CrossPointSettings.h"
#include "../../activities/RenderLock.h"

namespace fui = freeink::ui;

namespace {

static const char* TAG = "AppStore";

// FORK CHANGE: also Vietnamese while the saved language is Vietnamese but its
// pack is not loaded yet (first boot after an OTA, before the store fetches it).
bool isViFallback() {
  return !I18N.hasLanguagePack() && SETTINGS.language == static_cast<uint8_t>(Language::VI);
}

bool isVi() { return I18N.getLanguage() == Language::VI || isViFallback(); }

const char* storeTr(const StrId id, const char* viFallback) {
  return isViFallback() ? viFallback : I18N.get(id);
}

// --- resource packs ------------------------------------------------------------

// A file counts as present when its size matches; the hash is checked once,
// right after download, not on every list rebuild (packs reach 28 MB).
bool resourceFilePresent(const ResourceFile& file) {
  HalFile f;
  if (!Storage.exists(file.path) || !Storage.openFileForRead(TAG, file.path, f)) return false;
  return f.fileSize64() == file.size;
}

bool resourcePackInstalled(const ResourcePack& pack) {
  for (size_t i = 0; i < pack.count; ++i)
    if (!resourceFilePresent(pack.files[i])) return false;
  return true;
}

bool fileMatchesSha256(const char* path, const uint8_t expected[32]) {
  return DictionaryCatalog::verifyFileSha256(path, expected);
}

// Parent directory of a card path ("/apps/pet-v2/x.bin" -> "/apps/pet-v2").
std::string parentOf(const char* path) {
  const char* slash = std::strrchr(path, '/');
  return slash && slash != path ? std::string(path, slash) : std::string("/");
}

// Where a catalog item sits on the card, or "" when it is not installed.
std::string installedPathOf(const StoreItem& item) {
  if (item.resources) return resourcePackInstalled(*item.resources) ? std::string(item.folder) : std::string();
  std::string path = std::string(item.folder) + "/" + item.filename;
  if (Storage.exists(path.c_str())) return path;
  path = std::string("/sdcard") + item.folder + "/" + item.filename;
  if (Storage.exists(path.c_str())) return path;
  return "";
}

// Language packs: whether the saved interface language uses this pack file.
bool languagePackNeeded(const StoreItem& item) {
  if (SETTINGS.languagePack[0]) return strcmp(SETTINGS.languagePack, item.filename) == 0;
  if (uilanguage::builtIn(SETTINGS.language)) return false;
  char wanted[sizeof(SETTINGS.languagePack)];
  return uilanguage::defaultPackFilename(SETTINGS.language, wanted, sizeof(wanted)) &&
         strcmp(wanted, item.filename) == 0;
}

// The firmware build a language pack was last fetched for. A pack carries no
// ABI word of its own, and its keys follow the firmware's string table.
std::string languagePackStampPath(const StoreItem& item) {
  return std::string("/.crosspoint/") + item.filename + ".abi";
}

std::string firmwareAbiText() {
  char abi[12];
  snprintf(abi, sizeof(abi), "%08x", static_cast<unsigned>(native_module::firmwareAbi()));
  return abi;
}

bool isOutdated(const StoreItem& item) {
  if (item.resources) return false;  // pinned content: never part of "update all"
  if (item.languagePack) {
    if (!languagePackNeeded(item)) return false;
    if (installedPathOf(item).empty()) return true;
    const std::string stamp = languagePackStampPath(item);
    return !Storage.exists(stamp.c_str()) || Storage.readFile(stamp.c_str()) != firmwareAbiText().c_str();
  }
  if (!item.module) return false;
  const std::string path = installedPathOf(item);
  return !path.empty() && native_module::fileAbi(path.c_str()) != native_module::firmwareAbi();
}

// The firmware build (module ABI) whose update prompt was last shown, so a
// "later" is not asked again on every boot of the same firmware.
constexpr char kPromptedPath[] = "/.crosspoint/modules-prompted.txt";

}  // namespace

AppStoreActivity::AppStoreActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("AppStore", renderer, mappedInput), categoryNavs_(kCategoryCount) {}

fui::ListNav& AppStoreActivity::activeNav() {
  if (categoryNavs_.size() != kCategoryCount) categoryNavs_.assign(kCategoryCount, fui::ListNav{});
  const int idx = std::clamp(static_cast<int>(currentCategory), 0, kCategoryCount - 1);
  return categoryNavs_[idx];
}

std::unique_ptr<Activity> AppStoreActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return std::make_unique<AppStoreActivity>(renderer, mappedInput);
}

std::unique_ptr<Activity> AppStoreActivity::createUpdater(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                          const bool fromShelf) {
  auto store = std::make_unique<AppStoreActivity>(renderer, mappedInput);
  store->updaterMode = true;
  store->exitViaShelf = fromShelf;
  return store;
}

int AppStoreActivity::outdatedCount() {
  int count = 0;
  for (size_t i = 0; i < kStoreItemCount; ++i)
    if (isOutdated(kStoreItems[i])) ++count;
  return count;
}

bool AppStoreActivity::takeBootPrompt() {
  char abi[12];
  snprintf(abi, sizeof(abi), "%08x", static_cast<unsigned>(native_module::firmwareAbi()));
  if (Storage.exists(kPromptedPath) && Storage.readFile(kPromptedPath) == abi) return false;
  if (outdatedCount() == 0) return false;
  Storage.writeFile(kPromptedPath, String(abi));
  return true;
}

void AppStoreActivity::onEnter() {
  toybox::ensureFonts(renderer);
  downloading = false;
  startDownloadPending = false;
  selectedIsDict_ = false;
  dictRefreshPending_ = false;
  pendingAction = PendingAction::None;
  batchKind = BatchKind::None;
  categoryNavs_.assign(kCategoryCount, fui::ListNav{});
  selectedDictLang_.clear();
  rebuildRows();
  focusZone_ = listCount() > 0 ? FocusZone::List : FocusZone::Dropdown;
  UiListActivity::onEnter();
  app.on(ACTION_CATEGORY, &AppStoreActivity::categoryActionTrampoline, this);
  app.on(ACTION_DICT_LANG, &AppStoreActivity::dictLangActionTrampoline, this);
  app.on(ACTION_DOWNLOAD_ALL, &AppStoreActivity::downloadAllActionTrampoline, this);
  if (updaterMode) {
    if (outdatedCount() == 0)
      pendingAction = PendingAction::Finish;
    else
      showUpdatePrompt();
  }
}

void AppStoreActivity::leave() {
  if (exitViaShelf)
    shelf::leave(renderer, mappedInput);
  else
    finish();
}

void AppStoreActivity::showUpdatePrompt() {
  const char* btns[] = {storeTr(StrId::STR_APPSTORE_UPDATE_NOW, "Cập nhật ngay"),
                        storeTr(StrId::STR_APPSTORE_LATER, "Để sau")};
  char msg[192];
  snprintf(msg, sizeof(msg),
           storeTr(StrId::STR_APPSTORE_UPDATE_PROMPT_FORMAT,
                   "Firmware vừa được cập nhật. %d trò chơi/ứng dụng cần tải bản mới để chạy được."),
           outdatedCount());
  optionPopup.showMessage(storeTr(StrId::STR_APPSTORE_UPDATE_APPS, "Cập nhật ứng dụng"), msg, btns, 2, 0,
                          [this](const int choice) {
                            pendingAction = choice == 0 ? PendingAction::UpdateAll : PendingAction::Finish;
                          });
  requestUpdate();
}

bool AppStoreActivity::preventAutoSleep() { return downloading || startDownloadPending; }

bool AppStoreActivity::skipLoopDelay() { return downloading || startDownloadPending; }

// --- catalog helpers ---------------------------------------------------------

bool AppStoreActivity::isItemInstalled(const StoreItem& item) const { return !installedPathOf(item).empty(); }

std::string AppStoreActivity::getInstalledPath(const StoreItem& item) const {
  std::string fullPath = std::string(item.folder) + "/" + item.filename;
  if (Storage.exists(fullPath.c_str())) return fullPath;
  std::string sdPath = std::string("/sdcard") + item.folder + "/" + item.filename;
  if (Storage.exists(sdPath.c_str())) return sdPath;
  return fullPath;
}

const char* AppStoreActivity::displayName(const StoreItem& item) const {
  return (isVi() && item.viName && *item.viName) ? item.viName : item.name;
}

const char* AppStoreActivity::dictDisplayName(const RemoteDictEntry& entry) const {
  return (isVi() && !entry.viName.empty()) ? entry.viName.c_str() : entry.name.c_str();
}

void AppStoreActivity::rebuildRows() {
  rows_.clear();
  downloadAllCount_ = 0;
  downloadAllBytes_ = 0;
  downloadAllLabel_.clear();

  if (currentCategory == StoreCategory::Dictionaries) {
    if (!selectedDictLang_.empty()) {
      bool known = false;
      for (const auto& l : dictCatalog_.languages) {
        if (l.code == selectedDictLang_) {
          known = true;
          break;
        }
      }
      if (!known) selectedDictLang_.clear();
    }
    updateDictLangLabel();

    Row actionRow;
    actionRow.catalogIndex = -2;
    actionRow.isDict = true;
    rows_.push_back(actionRow);

    for (size_t i = 0; i < dictCatalog_.entries.size(); ++i) {
      if (!DictionaryCatalog::matchesLang(dictCatalog_.entries[i], selectedDictLang_)) continue;
      Row row;
      row.catalogIndex = static_cast<int>(i);
      row.isDict = true;
      row.installed = DictionaryCatalog::isInstalled(dictCatalog_.entries[i]);
      rows_.push_back(row);
    }

    rowItems_.assign(rows_.size(), fui::ListItem{});
    for (size_t i = 0; i < rows_.size(); ++i) {
      rowItems_[i].actionValue = static_cast<int16_t>(i);
      if (rows_[i].catalogIndex == -2) {
        const bool online = WiFi.status() == WL_CONNECTED;
        rowItems_[i].label = dictCatalog_.loaded
                                 ? storeTr(StrId::STR_APPSTORE_REFRESH_CATALOG, "Cập nhật danh sách")
                                 : (online ? storeTr(StrId::STR_APPSTORE_LOAD_DICT_CATALOG, "Tải danh sách từ điển")
                                           : storeTr(StrId::STR_APPSTORE_CONNECT_WIFI_TO_LOAD, "Kết nối Wi-Fi để tải"));
        rowItems_[i].value = ">";
        rowItems_[i].labelBold = true;
        rowItems_[i].icon = fui::bitmapFromIcon(online || dictCatalog_.loaded ? extra_rotate_cw_32 : navicons::Wifi32);
        continue;
      }
      const RemoteDictEntry& entry = dictCatalog_.entries[rows_[i].catalogIndex];
      rowItems_[i].label = dictDisplayName(entry);
      rowItems_[i].subtitle =
          (isVi() && !entry.subtitleVi.empty()) ? entry.subtitleVi.c_str() : entry.subtitleEn.c_str();
      rowItems_[i].value = rows_[i].installed ? storeTr(StrId::STR_APPSTORE_BADGE_INSTALLED, "ĐÃ CÀI")
                                              : storeTr(StrId::STR_APPSTORE_BADGE_GET, "TẢI VỀ");
      rowItems_[i].icon = fui::bitmapFromIcon(extra_dictionary_32);
    }
    return;
  }

  const int outdated = outdatedCount();
  if (outdated > 0) {
    Row all;
    all.catalogIndex = -1;
    rows_.push_back(all);
    char label[64];
    snprintf(label, sizeof(label), storeTr(StrId::STR_APPSTORE_UPDATE_ALL_FORMAT, "Cập nhật tất cả (%d)"), outdated);
    updateAllLabel_ = label;
  }
  for (size_t i = 0; i < kStoreItemCount; ++i) {
    const StoreItem& item = kStoreItems[i];
    // "All" is the games and apps; languages, dictionaries and resources have their own tabs.
    if (currentCategory == StoreCategory::All
            ? item.category != StoreCategory::Games && item.category != StoreCategory::Apps
            : item.category != currentCategory)
      continue;
    Row row;
    row.catalogIndex = static_cast<int>(i);
    row.installed = isItemInstalled(item);
    row.outdated = row.installed && isOutdated(item);
    rows_.push_back(row);
    if (currentCategory != StoreCategory::Languages && (!row.installed || row.outdated)) {
      ++downloadAllCount_;
      downloadAllBytes_ += item.sizeBytes;
    }
  }
  if (downloadAllCount_ > 0) {
    char label[64];
    snprintf(label, sizeof(label), storeTr(StrId::STR_APPSTORE_DOWNLOAD_ALL_FORMAT, "Tải tất cả (%d)"),
             downloadAllCount_);
    downloadAllLabel_ = label;
  } else if (focusZone_ == FocusZone::DownloadAll) {
    focusZone_ = listCount() > 0 ? FocusZone::List : FocusZone::Dropdown;
  }

  rowItems_.assign(rows_.size(), fui::ListItem{});
  for (size_t i = 0; i < rows_.size(); ++i) {
    rowItems_[i].actionValue = static_cast<int16_t>(i);
    if (rows_[i].catalogIndex < 0) {
      rowItems_[i].label = updateAllLabel_.c_str();
      rowItems_[i].value = ">";
      rowItems_[i].labelBold = true;
      rowItems_[i].icon = fui::bitmapFromIcon(extra_rotate_cw_32);
      continue;
    }
    const StoreItem& item = kStoreItems[rows_[i].catalogIndex];
    rowItems_[i].label = displayName(item);
    rowItems_[i].value = rows_[i].outdated    ? storeTr(StrId::STR_APPSTORE_BADGE_UPDATE, "CẬP NHẬT")
                         : rows_[i].installed ? storeTr(StrId::STR_APPSTORE_BADGE_INSTALLED, "ĐÃ CÀI")
                                              : storeTr(StrId::STR_APPSTORE_BADGE_GET, "TẢI VỀ");
    if (item.category == StoreCategory::Languages) {
      rowItems_[i].icon = fui::bitmapFromIcon(navicons::Translate32);
    } else if (const freeink::Icon* icon = shelf::iconForStoreItem(item.id, item.name, item.filename)) {
      rowItems_[i].icon = fui::bitmapFromIcon(*icon);
    }
    rowItems_[i].actionValue = static_cast<int16_t>(i);
  }
}

// --- category dropdown -------------------------------------------------------

const char* AppStoreActivity::categoryLabel(const StoreCategory category) const {
  switch (category) {
    case StoreCategory::All:
      return storeTr(StrId::STR_RT_ALL, "Tất cả");
    case StoreCategory::Games:
      return storeTr(StrId::STR_HOME_GAMES, "Trò chơi");
    case StoreCategory::Apps:
      return storeTr(StrId::STR_HOME_APPS, "Ứng dụng");
    case StoreCategory::Languages:
      return storeTr(StrId::STR_WORDS_TRANSLATIONS, "Ngôn ngữ");
    case StoreCategory::Dictionaries:
      return storeTr(StrId::STR_SETTINGS_DICTIONARIES, "Từ điển");
    default:
      return storeTr(StrId::STR_APPSTORE_CAT_RESOURCES, "Tài nguyên");
  }
}

void AppStoreActivity::selectCategory(const StoreCategory category) {
  currentCategory = category;
  if (category == StoreCategory::Dictionaries) {
    if (!dictCatalog_.loaded) dictCatalog_.loadFromCache();
    if (WiFi.status() == WL_CONNECTED && !dictCatalog_.fetchedFromNetwork) dictRefreshPending_ = true;
  }
  rebuildRows();
  focusZone_ = listCount() > 0 ? FocusZone::List : FocusZone::Dropdown;
  auto& n = activeNav();
  n.selected = 0;
  n.top = 0;
  n.followOnBuild = true;
  requestUpdate();
}

void AppStoreActivity::openCategoryPicker() {
  if (optionPopup.isActive()) return;
  const char* labels[kCategoryCount];
  for (int i = 0; i < kCategoryCount; ++i) labels[i] = categoryLabel(static_cast<StoreCategory>(i));
  optionPopup.show(storeTr(StrId::STR_APPSTORE_CATEGORY, "Danh mục"), labels, kCategoryCount,
                   static_cast<int>(currentCategory),
                   [this](const int choice) {
                     if (choice >= 0 && choice < kCategoryCount) {
                       const auto next = static_cast<StoreCategory>(choice);
                       if (next != currentCategory) selectCategory(next);
                     }
                   });
  requestUpdate();
}

void AppStoreActivity::categoryActionTrampoline(const fui::ActionEvent&, void* user) {
  auto* self = static_cast<AppStoreActivity*>(user);
  if (self->optionPopup.isActive()) return;
  self->focusZone_ = FocusZone::Dropdown;
  haptic_feedback::touchAction();
  self->app.clearTapFlash();
  self->openCategoryPicker();
}

bool AppStoreActivity::hasDictLangFilter() const {
  return currentCategory == StoreCategory::Dictionaries && !dictCatalog_.languages.empty();
}

void AppStoreActivity::updateDictLangLabel() {
  size_t count = 0;
  for (const auto& e : dictCatalog_.entries) {
    if (DictionaryCatalog::matchesLang(e, selectedDictLang_)) ++count;
  }
  const char* baseName = storeTr(StrId::STR_RT_ALL, "Tất cả");
  if (!selectedDictLang_.empty()) {
    for (const auto& l : dictCatalog_.languages) {
      if (l.code == selectedDictLang_) {
        baseName = (isVi() && !l.viName.empty()) ? l.viName.c_str() : l.name.c_str();
        break;
      }
    }
  }
  char buf[64];
  snprintf(buf, sizeof(buf), "%s (%zu)", baseName, count);
  dictLangLabelBuf_ = buf;
}

void AppStoreActivity::openDictLangPicker() {
  if (optionPopup.isActive() || !hasDictLangFilter()) return;
  std::vector<std::string> options;
  options.reserve(1 + dictCatalog_.languages.size());
  char buf[64];
  snprintf(buf, sizeof(buf), "%s (%zu)", storeTr(StrId::STR_RT_ALL, "Tất cả"), dictCatalog_.entries.size());
  options.emplace_back(buf);

  int currentIdx = 0;
  for (size_t i = 0; i < dictCatalog_.languages.size(); ++i) {
    const auto& l = dictCatalog_.languages[i];
    size_t count = 0;
    for (const auto& e : dictCatalog_.entries) {
      if (DictionaryCatalog::matchesLang(e, l.code)) ++count;
    }
    const char* name = (isVi() && !l.viName.empty()) ? l.viName.c_str() : l.name.c_str();
    snprintf(buf, sizeof(buf), "%s (%zu)", name, count);
    options.emplace_back(buf);
    if (l.code == selectedDictLang_) currentIdx = static_cast<int>(i + 1);
  }

  optionPopup.show(storeTr(StrId::STR_APPSTORE_FILTER_LANGUAGE, "Chọn ngôn ngữ"), "", options, currentIdx,
                   [this](const int choice) {
                     if (choice < 0 || choice > static_cast<int>(dictCatalog_.languages.size())) return;
                     const std::string next = choice == 0 ? std::string() : dictCatalog_.languages[choice - 1].code;
                     if (next == selectedDictLang_) return;
                     selectedDictLang_ = next;
                     rebuildRows();
                     focusZone_ = listCount() > 0 ? FocusZone::List : FocusZone::LangFilter;
                     auto& n = activeNav();
                     n.selected = 0;
                     n.top = 0;
                     n.followOnBuild = true;
                     requestUpdate();
                   });
  requestUpdate();
}

void AppStoreActivity::dictLangActionTrampoline(const fui::ActionEvent&, void* user) {
  auto* self = static_cast<AppStoreActivity*>(user);
  if (self->optionPopup.isActive() || !self->hasDictLangFilter()) return;
  self->focusZone_ = FocusZone::LangFilter;
  haptic_feedback::touchAction();
  self->app.clearTapFlash();
  self->openDictLangPicker();
}

// --- screen ------------------------------------------------------------------

void AppStoreActivity::drawChrome() {
  pixelui::drawHeader(renderer, storeTr(StrId::STR_APPSTORE_TITLE, "Cửa hàng ứng dụng"), true);
}

void AppStoreActivity::buildScreen(UiScreen& screen) {
  pixelui::FontScope fonts(uiTarget, renderer, isVi() || I18N.getLanguage() != Language::EN);
  uiTarget.setFont(0, toybox::kButtonFontId);
  uiTarget.setFont(4, toybox::kLibraryFontId);
  const int hints = mappedInput.hasTouch() ? 0 : UITheme::getInstance().getMetrics().buttonHintsHeight;
  pixelui::begin(screen, hints);

  const auto makeDropProps = [](const char* label, const char* value, fui::ActionId action, bool focused) {
    fui::DropdownProps drop;
    drop.label = label;
    drop.value = value;
    drop.action = action;
    drop.inputMask = fui::InputTouch;
    drop.labelText.font = 0;
    drop.labelText.bold = !chrome::lightHeader;
    drop.valueText.font = 0;
    drop.valueText.align = fui::TextAlign::Right;
    drop.valueText.bold = true;
    drop.styles = chrome::lightHeader ? lightui::controlStyles() : pixelui::buttonStyles();
    drop.styles.normal.borderWidth = 1;
    drop.styles.selected.borderWidth = drop.styles.focused.borderWidth = drop.styles.active.borderWidth = 1;
    drop.radius = lightui::radius();
    drop.minTouchSize = 44;
    drop.padding = {6, 12, 6, 12};
    if (focused) drop.state = fui::StateSelected;
    return drop;
  };

  const bool showLangFilter = hasDictLangFilter();
  const auto dropBand = screen.takeTop(46, showLangFilter ? 6 : 10);
  fui::dropdown(screen.frame(), dropBand,
                makeDropProps(storeTr(StrId::STR_APPSTORE_CATEGORY, "Danh mục"), categoryLabel(currentCategory),
                              ACTION_CATEGORY, focusZone_ == FocusZone::Dropdown && buttonFocus));

  if (showLangFilter) {
    const auto langBand = screen.takeTop(44, 10);
    fui::dropdown(screen.frame(), langBand,
                  makeDropProps(storeTr(StrId::STR_LANGUAGE, "Ngôn ngữ"), dictLangLabelBuf_.c_str(), ACTION_DICT_LANG,
                                focusZone_ == FocusZone::LangFilter && buttonFocus));
  }

  if (downloadAllCount_ > 0) {
    const auto band = screen.takeBottom(52, 10);
    downloadAllBtn_ = {};
    downloadAllBtn_.label = downloadAllLabel_.c_str();
    downloadAllBtn_.action = ACTION_DOWNLOAD_ALL;
    downloadAllBtn_.value = 0;
    downloadAllBtn_.inputMask = fui::InputTouch;
    downloadAllBtn_.text.font = 0;
    downloadAllBtn_.text.bold = !chrome::lightHeader;
    downloadAllBtn_.text.align = fui::TextAlign::Center;
    downloadAllBtn_.text.maxLines = 1;
    downloadAllBtn_.styles = chrome::lightHeader ? lightui::controlStyles() : pixelui::buttonStyles();
    downloadAllBtn_.styles.normal.borderWidth = 1;
    downloadAllBtn_.styles.selected.borderWidth = downloadAllBtn_.styles.focused.borderWidth =
        downloadAllBtn_.styles.active.borderWidth = 1;
    downloadAllBtn_.radius = lightui::radius();
    downloadAllBtn_.minTouchSize = 44;
    if (focusZone_ == FocusZone::DownloadAll && buttonFocus) downloadAllBtn_.state = fui::StateSelected;
    screen.button(downloadAllBtn_, band);
  }

  fui::ListProps props;
  props.items = rowItems_.data();
  props.count = static_cast<uint16_t>(rowItems_.size());
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;  // physical buttons stay in loop()
  settingsui::styleRows(props);
  props.labelText.maxLines = 1;
  props.subtitleText.maxLines = 2;
  syncListViewport(screen, props);
  if (focusZone_ != FocusZone::List) {
    props.rowStyles.selected = props.rowStyles.normal;
    props.selectionMarker = fui::SelectionMarker::None;
  }
  if (chrome::lightHeader)
    fui::list(screen.frame(), screen.body(), props);
  else
    pixelui::list(screen, props, false, true, pixelui::kBorder, true);
}

void AppStoreActivity::drawDownloadPopup() {
  char msg[96];
  const int percent =
      downloadTotal > 0 ? static_cast<int>(static_cast<uint64_t>(downloadProgress) * 100 / downloadTotal) : 0;
  const char* name = "";
  if (selectedIsDict_) {
    if (selectedCatalogIndex >= 0 && selectedCatalogIndex < static_cast<int>(dictCatalog_.entries.size())) {
      name = dictDisplayName(dictCatalog_.entries[selectedCatalogIndex]);
    }
  } else if (selectedCatalogIndex >= 0 && selectedCatalogIndex < static_cast<int>(kStoreItemCount)) {
    name = displayName(kStoreItems[selectedCatalogIndex]);
  }
  if (batchKind == BatchKind::UpdateAll)
    snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_UPDATING_FORMAT, "Cập nhật %s (%d/%d)... %d%%"), name,
             updateOk + updateFailed + 1, updateTotal, percent);
  else if (batchKind == BatchKind::DownloadAll)
    snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_DOWNLOADING_BATCH_FORMAT, "Đang tải %s (%d/%d)... %d%%"),
             name, updateOk + updateFailed + 1, updateTotal, percent);
  else
    snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_DOWNLOADING_FORMAT, "Đang tải %s... %d%%"), name, percent);
  const Rect box = GUI.drawPopup(renderer, msg);
  GUI.fillPopupProgress(renderer, box, percent);
}

void AppStoreActivity::render(RenderLock&& lock) {
  if (downloading) {
    renderer.clearScreen();
    drawChrome();
    renderUi();
    drawDownloadPopup();  // the theme popup pushes the frame itself
    return;
  }
  if (optionPopup.isActive()) {
    // Repaint the store under the dialog so it never stacks on a stale frame
    // (e.g. the progress popup that preceded a result notice).
    renderer.clearScreen();
    drawChrome();
    renderUi();
    optionPopup.processRender(renderer, mappedInput);
    return;
  }
  UiListActivity::render(std::move(lock));
}

// --- input -------------------------------------------------------------------

bool AppStoreActivity::handleCustomInput() {
  return optionPopup.handleInput(mappedInput, [this] { requestUpdate(); });
}

void AppStoreActivity::onRowAction(const fui::ActionEvent& event) {
  haptic_feedback::touchAction(event.longPress);
  focusZone_ = FocusZone::List;
  activeNav().selected = event.value;
  activateIndex(event.value);
}

bool AppStoreActivity::handleButtons() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    haptic_feedback::touchAction();
    leave();
    return true;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    if (focusZone_ == FocusZone::Dropdown) {
      haptic_feedback::touchAction();
      openCategoryPicker();
      return true;
    }
    if (focusZone_ == FocusZone::LangFilter && hasDictLangFilter()) {
      haptic_feedback::touchAction();
      openDictLangPicker();
      return true;
    }
    if (focusZone_ == FocusZone::DownloadAll && downloadAllCount_ > 0) {
      haptic_feedback::touchAction();
      promptDownloadAll();
      return true;
    }
    const int selected = activeNav().selected;
    if (selected >= 0 && selected < listCount()) activateIndex(selected);
    return true;
  }
  return false;
}

void AppStoreActivity::navigateButtons() {
  buttonNavigator.onNextPress([this] {
    if (focusZone_ == FocusZone::Dropdown) {
      if (hasDictLangFilter()) {
        focusZone_ = FocusZone::LangFilter;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      } else if (listCount() > 0) {
        focusZone_ = FocusZone::List;
        moveSelectionTo(0);
      } else if (downloadAllCount_ > 0) {
        focusZone_ = FocusZone::DownloadAll;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      }
      return;
    }
    if (focusZone_ == FocusZone::LangFilter) {
      if (listCount() > 0) {
        focusZone_ = FocusZone::List;
        moveSelectionTo(0);
      } else if (downloadAllCount_ > 0) {
        focusZone_ = FocusZone::DownloadAll;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      } else {
        focusZone_ = FocusZone::Dropdown;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      }
      return;
    }
    if (focusZone_ == FocusZone::DownloadAll) {
      focusZone_ = FocusZone::Dropdown;
      buttonFocus = true;
      app.clearTapFlash();
      requestUpdate();
      return;
    }
    if (activeNav().selected + 1 < listCount()) {
      moveSelectionTo(activeNav().selected + 1);
    } else if (downloadAllCount_ > 0) {
      focusZone_ = FocusZone::DownloadAll;
      buttonFocus = true;
      app.clearTapFlash();
      requestUpdate();
    } else {
      focusZone_ = FocusZone::Dropdown;
      buttonFocus = true;
      app.clearTapFlash();
      requestUpdate();
    }
  });
  buttonNavigator.onPreviousPress([this] {
    if (focusZone_ == FocusZone::Dropdown) {
      if (downloadAllCount_ > 0) {
        focusZone_ = FocusZone::DownloadAll;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      } else if (listCount() > 0) {
        focusZone_ = FocusZone::List;
        moveSelectionTo(listCount() - 1);
      } else if (hasDictLangFilter()) {
        focusZone_ = FocusZone::LangFilter;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      }
      return;
    }
    if (focusZone_ == FocusZone::LangFilter) {
      focusZone_ = FocusZone::Dropdown;
      buttonFocus = true;
      app.clearTapFlash();
      requestUpdate();
      return;
    }
    if (focusZone_ == FocusZone::DownloadAll) {
      if (listCount() > 0) {
        focusZone_ = FocusZone::List;
        moveSelectionTo(listCount() - 1);
      } else if (hasDictLangFilter()) {
        focusZone_ = FocusZone::LangFilter;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      } else {
        focusZone_ = FocusZone::Dropdown;
        buttonFocus = true;
        app.clearTapFlash();
        requestUpdate();
      }
      return;
    }
    if (activeNav().selected > 0) {
      moveSelectionTo(activeNav().selected - 1);
    } else {
      focusZone_ = hasDictLangFilter() ? FocusZone::LangFilter : FocusZone::Dropdown;
      buttonFocus = true;
      app.clearTapFlash();
      requestUpdate();
    }
  });
  buttonNavigator.onNextContinuous([this] {
    if (listCount() <= 0) return;
    focusZone_ = FocusZone::List;
    const auto& n = activeNav();
    moveSelectionTo(ButtonNavigator::nextPageIndex(n.selected, listCount(), n.inputPageRows()));
  });
  buttonNavigator.onPreviousContinuous([this] {
    if (listCount() <= 0) return;
    focusZone_ = FocusZone::List;
    const auto& n = activeNav();
    moveSelectionTo(ButtonNavigator::previousPageIndex(n.selected, listCount(), n.inputPageRows()));
  });
}

void AppStoreActivity::downloadAllActionTrampoline(const fui::ActionEvent&, void* user) {
  auto* self = static_cast<AppStoreActivity*>(user);
  if (self->optionPopup.isActive() || self->downloadAllCount_ <= 0) return;
  self->focusZone_ = FocusZone::DownloadAll;
  haptic_feedback::touchAction();
  self->app.clearTapFlash();
  self->promptDownloadAll();
}

void AppStoreActivity::promptDownloadAll() {
  if (downloadAllCount_ <= 0) return;
  char sizeStr[32];
  if (downloadAllBytes_ >= 1024ULL * 1024ULL) {
    snprintf(sizeStr, sizeof(sizeStr), "%.1f MB", static_cast<double>(downloadAllBytes_) / (1024.0 * 1024.0));
  } else {
    snprintf(sizeStr, sizeof(sizeStr), "%u KB", static_cast<unsigned>((downloadAllBytes_ + 1023ULL) / 1024ULL));
  }
  char msg[192];
  snprintf(msg, sizeof(msg),
           storeTr(StrId::STR_APPSTORE_DOWNLOAD_ALL_PROMPT_FORMAT,
                   "Tải %d mục (%s) qua Wi-Fi? Chạm hoặc bấm Back khi đang tải để huỷ."),
           downloadAllCount_, sizeStr);
  const char* btns[] = {storeTr(StrId::STR_APPSTORE_DOWNLOAD_ALL, "Tải tất cả"),
                        storeTr(StrId::STR_CANCEL, "Hủy")};
  optionPopup.showMessage(storeTr(StrId::STR_APPSTORE_DOWNLOAD_ALL, "Tải tất cả"), msg, btns, 2, 0,
                          [this](const int choice) {
                            if (choice == 0) pendingAction = PendingAction::DownloadAll;
                          });
  requestUpdate();
}

void AppStoreActivity::activateIndex(const int index) {
  if (optionPopup.isActive() || index < 0 || index >= listCount()) return;
  focusZone_ = FocusZone::List;
  app.clearTapFlash();
  const Row& row = rows_[index];
  if (row.isDict) {
    if (row.catalogIndex == -2) {
      if (WiFi.status() == WL_CONNECTED)
        refreshDictCatalog();
      else
        checkWifiAndDownloadDict(-2);
      return;
    }
    if (row.installed)
      showDictActions(row.catalogIndex);
    else
      checkWifiAndDownloadDict(row.catalogIndex);
    return;
  }
  selectedIsDict_ = false;
  if (row.catalogIndex < 0) {
    startUpdateAll();
    return;
  }
  if (row.installed && !row.outdated)
    showItemActions(row.catalogIndex);
  else
    checkWifiAndDownload(row.catalogIndex);
}

void AppStoreActivity::showDictActions(const int dictIndex) {
  if (dictIndex < 0 || dictIndex >= static_cast<int>(dictCatalog_.entries.size())) return;
  selectedCatalogIndex = dictIndex;
  selectedIsDict_ = true;
  const char* btns[] = {storeTr(StrId::STR_APPSTORE_DOWNLOAD_AGAIN, "Tải lại"),
                        storeTr(StrId::STR_DELETE, "Xóa"), storeTr(StrId::STR_CANCEL, "Hủy")};
  optionPopup.show(dictDisplayName(dictCatalog_.entries[dictIndex]), btns, 3, 2,
                   [this](const int choice) {
                     if (choice == 0) pendingAction = PendingAction::Reinstall;
                     if (choice == 1) pendingAction = PendingAction::ConfirmDelete;
                   });
  requestUpdate();
}

void AppStoreActivity::showItemActions(const int catalogIndex) {
  selectedCatalogIndex = catalogIndex;
  selectedIsDict_ = false;
  if (kStoreItems[catalogIndex].resources || kStoreItems[catalogIndex].languagePack) {
    // Nothing to open: resource packs serve shelf apps and language packs are selected in Settings.
    const char* resBtns[] = {storeTr(StrId::STR_APPSTORE_DOWNLOAD_AGAIN, "Tải lại"),
                             storeTr(StrId::STR_DELETE, "Xóa"), storeTr(StrId::STR_CANCEL, "Hủy")};
    optionPopup.show(displayName(kStoreItems[catalogIndex]), resBtns, 3, 2,
                     [this](const int choice) {
                       if (choice == 0) pendingAction = PendingAction::Reinstall;
                       if (choice == 1) pendingAction = PendingAction::ConfirmDelete;
                     });
    requestUpdate();
    return;
  }
  const char* btns[] = {storeTr(StrId::STR_OPEN, "Mở"), storeTr(StrId::STR_DELETE, "Xóa"),
                        storeTr(StrId::STR_CANCEL, "Hủy")};
  const StoreItem& item = kStoreItems[catalogIndex];
  optionPopup.show(displayName(item), btns, 3, 0,
                   [this](const int choice) {
                     if (choice == 0) pendingAction = PendingAction::Open;
                     if (choice == 1) pendingAction = PendingAction::ConfirmDelete;
                   });
  requestUpdate();
}

void AppStoreActivity::showNotice(const char* title, const char* message) {
  const char* btns[] = {storeTr(StrId::STR_CLOSE, "Đóng")};
  optionPopup.showMessage(title, message, btns, 1, 0, nullptr);
  requestUpdate(true);
}

void AppStoreActivity::runPendingAction() {
  const PendingAction action = pendingAction;
  pendingAction = PendingAction::None;
  if (action == PendingAction::UpdateAll) {
    startUpdateAll();
    return;
  }
  if (action == PendingAction::DownloadAll) {
    startDownloadAll();
    return;
  }
  if (action == PendingAction::Finish) {
    leave();
    return;
  }
  if (action == PendingAction::WifiSetup) {
    launchWifiSetup();
    return;
  }
  if (selectedIsDict_) {
    if (selectedCatalogIndex < 0 || selectedCatalogIndex >= static_cast<int>(dictCatalog_.entries.size())) return;
    const RemoteDictEntry& entry = dictCatalog_.entries[selectedCatalogIndex];
    switch (action) {
      case PendingAction::ConfirmDelete: {
        const char* btns[] = {storeTr(StrId::STR_DELETE, "Xóa"), storeTr(StrId::STR_CANCEL, "Hủy")};
        char msg[128];
        snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_REMOVE_FROM_SD_FORMAT, "Xoá %s khỏi thẻ nhớ?"),
                 dictDisplayName(entry));
        optionPopup.showMessage(storeTr(StrId::STR_APPSTORE_DELETE_DICT, "Xoá từ điển"), msg, btns, 2, 1,
                                [this](const int choice) {
                                  if (choice == 0) pendingAction = PendingAction::Delete;
                                });
        requestUpdate();
        break;
      }
      case PendingAction::Reinstall:
        checkWifiAndDownloadDict(selectedCatalogIndex);
        break;
      case PendingAction::Delete:
        DictionaryCatalog::removeInstalled(entry);
        rebuildRows();
        requestUpdate();
        break;
      default:
        break;
    }
    return;
  }
  if (selectedCatalogIndex < 0 || selectedCatalogIndex >= static_cast<int>(kStoreItemCount)) return;
  const StoreItem& item = kStoreItems[selectedCatalogIndex];

  switch (action) {
    case PendingAction::Open:
      activityManager.pushActivity(DynamicAppActivity::create(getInstalledPath(item), renderer, mappedInput));
      break;
    case PendingAction::ConfirmDelete: {
      const char* btns[] = {storeTr(StrId::STR_DELETE, "Xóa"), storeTr(StrId::STR_CANCEL, "Hủy")};
      char msg[128];
      snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_REMOVE_FROM_SD_FORMAT, "Xoá %s khỏi thẻ nhớ?"),
               displayName(item));
      const char* title = item.languagePack ? storeTr(StrId::STR_APPSTORE_DELETE_LANG, "Xoá ngôn ngữ")
                                            : storeTr(StrId::STR_APPSTORE_DELETE_APP, "Xoá ứng dụng");
      optionPopup.showMessage(title, msg, btns, 2, 1,
                              [this](const int choice) {
                                if (choice == 0) pendingAction = PendingAction::Delete;
                              });
      requestUpdate();
      break;
    }
    case PendingAction::Reinstall:
      checkWifiAndDownload(selectedCatalogIndex);
      break;
    case PendingAction::Delete:
      if (item.resources) {
        for (size_t i = 0; i < item.resources->count; ++i) Storage.remove(item.resources->files[i].path);
        rebuildRows();
        requestUpdate();
        break;
      }
      Storage.remove(getInstalledPath(item).c_str());
      if (item.languagePack)
        Storage.remove(languagePackStampPath(item).c_str());
      else {
        shelf::refreshApps();
        homemenu::pruneUnavailableShortcuts();
        if (Storage.ready()) quickmenu::Store::instance().prune(shelf::hasItem);
      }
      rebuildRows();
      requestUpdate();
      break;
    case PendingAction::WifiSetup:
      launchWifiSetup();
      break;
    default:
      break;
  }
}

void AppStoreActivity::loop() {
  if (dictRefreshPending_) {
    dictRefreshPending_ = false;
    refreshDictCatalog(true);
    return;
  }
  if (startDownloadPending) {
    startDownloadPending = false;
    executeDownload();
    return;
  }
  if (downloading) return;
  if (pendingAction != PendingAction::None && !optionPopup.isActive()) {
    runPendingAction();
    return;
  }
  UiListActivity::loop();
}

// --- download ----------------------------------------------------------------

void AppStoreActivity::beginDownload(const int catalogIndex) {
  selectedIsDict_ = false;
  selectedCatalogIndex = catalogIndex;
  downloading = true;
  downloadProgress = 0;
  downloadTotal = kStoreItems[catalogIndex].sizeBytes;
  cancelDownload = false;
  startDownloadPending = true;
  requestUpdate(true);
}

void AppStoreActivity::beginDictDownload(const int dictIndex) {
  if (dictIndex < 0 || dictIndex >= static_cast<int>(dictCatalog_.entries.size())) return;
  selectedIsDict_ = true;
  selectedCatalogIndex = dictIndex;
  downloading = true;
  downloadProgress = 0;
  downloadTotal = dictCatalog_.entries[dictIndex].sizeBytes;
  cancelDownload = false;
  startDownloadPending = true;
  requestUpdate(true);
}

void AppStoreActivity::checkWifiAndDownload(const int catalogIndex) {
  selectedIsDict_ = false;
  selectedCatalogIndex = catalogIndex;
  if (WiFi.status() == WL_CONNECTED) {
    beginDownload(catalogIndex);
    return;
  }
  const char* btns[] = {storeTr(StrId::STR_CONNECT, "Kết nối"), storeTr(StrId::STR_CANCEL, "Hủy")};
  optionPopup.showMessage(storeTr(StrId::STR_APPSTORE_WIFI_NOT_CONNECTED, "Chưa kết nối Wi-Fi"),
                          storeTr(StrId::STR_APPSTORE_WIFI_NEEDED_APPS, "Cần Wi-Fi để tải ứng dụng. Chọn mạng ngay?"),
                          btns, 2, 0, [this](const int choice) {
                            if (choice == 0) pendingAction = PendingAction::WifiSetup;
                          });
  requestUpdate();
}

void AppStoreActivity::checkWifiAndDownloadDict(const int dictIndex) {
  selectedIsDict_ = true;
  selectedCatalogIndex = dictIndex;
  if (WiFi.status() == WL_CONNECTED) {
    if (dictIndex == -2)
      refreshDictCatalog();
    else
      beginDictDownload(dictIndex);
    return;
  }
  const char* btns[] = {storeTr(StrId::STR_CONNECT, "Kết nối"), storeTr(StrId::STR_CANCEL, "Hủy")};
  optionPopup.showMessage(storeTr(StrId::STR_APPSTORE_WIFI_NOT_CONNECTED, "Chưa kết nối Wi-Fi"),
                          storeTr(StrId::STR_APPSTORE_WIFI_NEEDED_DICTS, "Cần Wi-Fi để tải từ điển. Chọn mạng ngay?"),
                          btns, 2, 0, [this](const int choice) {
                            if (choice == 0) pendingAction = PendingAction::WifiSetup;
                          });
  requestUpdate();
}

void AppStoreActivity::launchWifiSetup() {
  auto wifi = makeUniqueNoThrow<WifiSelectionActivity>(renderer, mappedInput);
  if (!wifi) {
    showNotice(storeTr(StrId::STR_ERROR, "Lỗi"),
               storeTr(StrId::STR_APPSTORE_WIFI_LOW_MEMORY, "Không đủ bộ nhớ để mở Wi-Fi."));
    return;
  }
  startActivityForResult(std::move(wifi), [this](const ActivityResult& res) {
    const bool online = !res.isCancelled && WiFi.status() == WL_CONNECTED;
    if (isBatchActive()) {
      if (online) {
        startNextUpdate();
      } else {
        updateFailed += static_cast<int>(updateQueue.size());
        updateQueue.clear();
        finishUpdates();
      }
    } else if (online && selectedIsDict_) {
      if (selectedCatalogIndex == -2) {
        refreshDictCatalog();
      } else if (selectedCatalogIndex >= 0) {
        beginDictDownload(selectedCatalogIndex);
      } else {
        requestUpdate();
      }
    } else if (online && selectedCatalogIndex >= 0) {
      beginDownload(selectedCatalogIndex);
    } else {
      requestUpdate();
    }
  });
}

void AppStoreActivity::refreshDictCatalog(const bool silentIfCached) {
  std::string err;
  if (dictCatalog_.fetchAndSave(isViFallback(), &err)) {
    rebuildRows();
    auto& n = activeNav();
    if (n.selected < 0 && listCount() > 0) n.selected = 0;
    requestUpdate();
    return;
  }
  if (silentIfCached && dictCatalog_.loaded) {
    requestUpdate();
    return;
  }
  rebuildRows();
  showNotice(storeTr(StrId::STR_APPSTORE_LOAD_FAILED, "Tải về thất bại"), err.c_str());
}

// --- batch download / update all ---------------------------------------------

void AppStoreActivity::startUpdateAll() {
  updateQueue.clear();
  for (size_t i = 0; i < kStoreItemCount; ++i)
    if (isOutdated(kStoreItems[i])) updateQueue.push_back(static_cast<int>(i));
  if (updateQueue.empty()) return;
  batchKind = BatchKind::UpdateAll;
  updateTotal = static_cast<int>(updateQueue.size());
  updateOk = updateFailed = 0;
  if (WiFi.status() == WL_CONNECTED)
    startNextUpdate();
  else
    launchWifiSetup();  // joins a saved network on its own when one is in range
}

void AppStoreActivity::startDownloadAll() {
  updateQueue.clear();
  uint64_t neededBytes = 0;
  for (const auto& row : rows_) {
    if (row.catalogIndex < 0) continue;
    if (!row.installed || row.outdated) {
      updateQueue.push_back(row.catalogIndex);
      neededBytes += kStoreItems[row.catalogIndex].sizeBytes;
    }
  }
  if (updateQueue.empty()) return;

  uint64_t freeBytes = 0;
  if (Storage.freeBytes(freeBytes) && freeBytes < neededBytes + 512ULL * 1024ULL) {
    char msg[160];
    snprintf(msg, sizeof(msg),
             storeTr(StrId::STR_APPSTORE_CARD_SPACE_FORMAT, "Thẻ nhớ cần thêm khoảng %u MB trống."),
             static_cast<unsigned>((neededBytes - freeBytes + 1048575ULL) / 1048576ULL + 1));
    updateQueue.clear();
    showNotice(storeTr(StrId::STR_APPSTORE_CARD_FULL, "Thẻ nhớ đầy"), msg);
    return;
  }

  batchKind = BatchKind::DownloadAll;
  updateTotal = static_cast<int>(updateQueue.size());
  updateOk = updateFailed = 0;
  if (WiFi.status() == WL_CONNECTED)
    startNextUpdate();
  else
    launchWifiSetup();
}

void AppStoreActivity::startNextUpdate() {
  if (updateQueue.empty()) {
    finishUpdates();
    return;
  }
  const int next = updateQueue.front();
  updateQueue.erase(updateQueue.begin());
  beginDownload(next);
}

void AppStoreActivity::finishUpdates() {
  const BatchKind finishedKind = batchKind;
  batchKind = BatchKind::None;
  shelf::refreshApps();
  rebuildRows();
  char msg[160];
  const char* title = finishedKind == BatchKind::DownloadAll
                          ? storeTr(StrId::STR_APPSTORE_DOWNLOAD_ALL, "Tải tất cả")
                          : storeTr(StrId::STR_APPSTORE_UPDATE_APPS, "Cập nhật ứng dụng");
  if (finishedKind == BatchKind::DownloadAll) {
    if (updateFailed == 0)
      snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_DOWNLOADED_ONE_FORMAT, "Đã tải %d trò chơi/ứng dụng."),
               updateOk);
    else
      snprintf(msg, sizeof(msg),
               storeTr(StrId::STR_APPSTORE_DOWNLOADED_PARTIAL_FORMAT,
                       "Đã tải %d/%d. %d mục chưa tải được, thử lại trong Cửa hàng."),
               updateOk, updateTotal, updateFailed);
  } else {
    if (updateFailed == 0)
      snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_UPDATED_ONE_FORMAT, "Đã cập nhật %d trò chơi/ứng dụng."),
               updateOk);
    else
      snprintf(msg, sizeof(msg),
               storeTr(StrId::STR_APPSTORE_UPDATED_PARTIAL_FORMAT,
                       "Đã cập nhật %d/%d. %d mục chưa cập nhật được, thử lại trong Cửa hàng."),
               updateOk, updateTotal, updateFailed);
  }
  const char* btns[] = {storeTr(StrId::STR_CLOSE, "Đóng")};
  optionPopup.showMessage(title, msg, btns, 1, 0,
                          [this](int) {
                            if (updaterMode) pendingAction = PendingAction::Finish;
                          });
  requestUpdate(true);
}

// Records the firmware build the pack was fetched for and, when the saved
// language was waiting for it (running in English since boot), switches to it.
bool AppStoreActivity::languagePackInstalled(const StoreItem& item) {
  Storage.writeFile(languagePackStampPath(item).c_str(), String(firmwareAbiText().c_str()));
  if (I18N.hasLanguagePack() || !languagePackNeeded(item)) return false;
  bool changed = false;
  {
    RenderLock lock(*this);
    changed = uilanguage::applyAtBoot();
  }
  if (changed) SETTINGS.saveToFile();
  return I18N.hasLanguagePack();
}

void AppStoreActivity::executeDownload() {
  if (selectedIsDict_) {
    executeDictDownload();
    return;
  }
  if (selectedCatalogIndex < 0 || selectedCatalogIndex >= static_cast<int>(kStoreItemCount)) {
    downloading = false;
    requestUpdate();
    return;
  }

  const StoreItem& item = kStoreItems[selectedCatalogIndex];
  if (item.resources) {
    executeResourceDownload(item);
    return;
  }

  // Check heap before TLS
  if (ESP.getFreeHeap() < HttpDownloader::MIN_TLS_FREE_HEAP ||
      ESP.getMaxAllocHeap() < HttpDownloader::MIN_TLS_MAX_ALLOC) {
    LOG_ERR(TAG, "Low heap before download: %u free, %u max block", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    downloading = false;
    if (isBatchActive()) {
      ++updateFailed;
      startNextUpdate();
      return;
    }
    showNotice(storeTr(StrId::STR_APPSTORE_LOW_MEMORY_TITLE, "Bộ nhớ quá thấp"),
               storeTr(StrId::STR_APPSTORE_LOW_MEMORY_TLS,
                       "Thiết bị thiếu RAM để mở kết nối bảo mật. Vui lòng thử lại sau."));
    return;
  }

  Storage.ensureDirectoryExists(item.folder);
  std::string destPath = std::string(item.folder) + "/" + item.filename;
  // Native modules are built per firmware (they link against its exact
  // headers), so they live under this firmware's ABI id.
  std::string url = "https://raw.githubusercontent.com/loitq07/CrossNext-for-Sticky/appstore";
  if (item.module) {
    char abiDir[24];
    snprintf(abiDir, sizeof(abiDir), "/modules/%08x", static_cast<unsigned>(native_module::firmwareAbi()));
    url += abiDir;
  }
  url += std::string(item.folder) + "/" + item.filename;

  LOG_INF(TAG, "Starting download: %s -> %s", url.c_str(), destPath.c_str());

  downloadProgress = 0;
  downloadTotal = item.sizeBytes;
  cancelDownload = false;
  lastRenderedPercent = -1;
  lastProgressUpdateMs = millis();

  auto progressCb = [this](size_t downloaded, size_t total) {
    downloadProgress = downloaded;
    if (total > 0) downloadTotal = total;

    // Pump inputs so Back or a tap anywhere cancels.
    mappedInput.update(true);
    if (mappedInput.wasReleased(MappedInputManager::Button::Back)) cancelDownload = true;
    int tx = 0, ty = 0;
    if (mappedInput.wasScreenTapped(tx, ty)) cancelDownload = true;

    const int percent =
        (downloadTotal > 0) ? static_cast<int>(static_cast<uint64_t>(downloadProgress) * 100 / downloadTotal) : 0;
    const unsigned long now = millis();
    if (percent >= 100 || lastRenderedPercent < 0 || percent >= lastRenderedPercent + 10 ||
        now - lastProgressUpdateMs >= 1500) {
      lastRenderedPercent = percent;
      lastProgressUpdateMs = now;
      requestUpdate(true);
    }
  };

  const HttpDownloader::DownloadError err =
      HttpDownloader::downloadToFile(url, destPath, progressCb, &cancelDownload);

  downloading = false;
  const bool languageActivated = err == HttpDownloader::OK && item.languagePack && languagePackInstalled(item);
  if (isBatchActive()) {
    if (err == HttpDownloader::OK) {
      ++updateOk;
    } else if (err == HttpDownloader::ABORTED) {
      updateFailed += 1 + static_cast<int>(updateQueue.size());  // cancel stops the whole run
      updateQueue.clear();
    } else {
      ++updateFailed;
    }
    startNextUpdate();
    return;
  }
  if (err == HttpDownloader::OK && item.languagePack) {
    haptic_feedback::touchAction();
    rebuildRows();
    showNotice(storeTr(StrId::STR_INSTALLED, "Đã cài đặt"),
               languageActivated ? storeTr(StrId::STR_APPSTORE_LANG_ACTIVATED,
                                           "Giao diện đã chuyển sang ngôn ngữ vừa tải.")
                                 : storeTr(StrId::STR_APPSTORE_LANG_HINT,
                                           "Chọn ngôn ngữ này trong Cài đặt > Hệ thống > Ngôn ngữ."));
  } else if (err == HttpDownloader::OK) {
    haptic_feedback::touchAction();
    shelf::refreshApps();
    rebuildRows();
    char msg[128];
    snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_READY_ON_SHELF_FORMAT, "%s đã sẵn sàng trên kệ Shelf."),
             displayName(item));
    showNotice(storeTr(StrId::STR_INSTALLED, "Đã cài đặt"), msg);
  } else if (err == HttpDownloader::ABORTED) {
    requestUpdate(true);
  } else {
    showNotice(storeTr(StrId::STR_DOWNLOAD_FAILED, "Tải về thất bại"),
               storeTr(StrId::STR_APPSTORE_DOWNLOAD_APP_FAILED,
                       "Không thể tải ứng dụng. Kiểm tra Wi-Fi rồi thử lại."));
  }
}

// Shared multi-file pack downloader: skips files already on card at matching
// size, streams to "<destPath>.part", verifies SHA-256, and atomically replaces
// the target. Used by both ResourcePack and remote StarDict dictionaries.
bool AppStoreActivity::downloadPackFiles(const std::vector<PackFileSpec>& files, const uint64_t totalBytes) {
  auto fail = [this](const StrId id, const char* viMsg) {
    downloading = false;
    if (isBatchActive()) {
      ++updateFailed;
      startNextUpdate();
      return;
    }
    showNotice(storeTr(StrId::STR_DOWNLOAD_FAILED, "Tải về thất bại"), storeTr(id, viMsg));
  };

  if (ESP.getFreeHeap() < HttpDownloader::MIN_TLS_FREE_HEAP ||
      ESP.getMaxAllocHeap() < HttpDownloader::MIN_TLS_MAX_ALLOC) {
    LOG_ERR(TAG, "Low heap before pack download: %u free, %u max block", ESP.getFreeHeap(),
            ESP.getMaxAllocHeap());
    fail(StrId::STR_APPSTORE_LOW_MEMORY_TLS,
         "Thiết bị thiếu RAM để mở kết nối bảo mật. Vui lòng thử lại sau.");
    return false;
  }

  uint64_t needed = 0;
  for (const auto& f : files)
    if (!f.present) needed += f.size;
  uint64_t freeBytes = 0;
  if (needed && Storage.freeBytes(freeBytes) && freeBytes < needed + needed / 20 + 512 * 1024) {
    char msg[160];
    snprintf(msg, sizeof(msg),
             storeTr(StrId::STR_APPSTORE_CARD_SPACE_FORMAT, "Thẻ nhớ cần thêm khoảng %u MB trống."),
             static_cast<unsigned>((needed - freeBytes + 1048575) / 1048576 + 1));
    downloading = false;
    if (isBatchActive()) {
      updateFailed += 1 + static_cast<int>(updateQueue.size());
      updateQueue.clear();
      startNextUpdate();
      return false;
    }
    showNotice(storeTr(StrId::STR_APPSTORE_CARD_FULL, "Thẻ nhớ đầy"), msg);
    return false;
  }

  downloadTotal = totalBytes;
  downloadProgress = 0;
  cancelDownload = false;
  lastRenderedPercent = -1;
  lastProgressUpdateMs = millis();
  uint64_t done = 0;

  for (const auto& file : files) {
    if (file.present) {
      done += file.size;
      downloadProgress = done;
      continue;
    }
    Storage.ensureDirectoryExists(parentOf(file.destPath.c_str()).c_str());
    const std::string part = file.destPath + ".part";
    LOG_INF(TAG, "Pack file %s -> %s", file.url.c_str(), file.destPath.c_str());

    auto progressCb = [this, done](size_t downloaded, size_t) {
      downloadProgress = done + downloaded;
      mappedInput.update(true);
      if (mappedInput.wasReleased(MappedInputManager::Button::Back)) cancelDownload = true;
      int tx = 0, ty = 0;
      if (mappedInput.wasScreenTapped(tx, ty)) cancelDownload = true;
      const int percent =
          downloadTotal ? static_cast<int>(static_cast<uint64_t>(downloadProgress) * 100 / downloadTotal) : 0;
      const unsigned long now = millis();
      if (percent >= 100 || lastRenderedPercent < 0 || percent >= lastRenderedPercent + 5 ||
          now - lastProgressUpdateMs >= 1500) {
        lastRenderedPercent = percent;
        lastProgressUpdateMs = now;
        requestUpdate(true);
      }
    };
    const HttpDownloader::DownloadError err = HttpDownloader::downloadToFile(file.url, part, progressCb, &cancelDownload);
    if (err == HttpDownloader::ABORTED) {
      Storage.remove(part.c_str());
      downloading = false;
      if (isBatchActive()) {
        updateFailed += 1 + static_cast<int>(updateQueue.size());
        updateQueue.clear();
        startNextUpdate();
        return false;
      }
      rebuildRows();
      requestUpdate(true);
      return false;
    }
    if (err != HttpDownloader::OK) {
      Storage.remove(part.c_str());
      rebuildRows();
      fail(StrId::STR_APPSTORE_PACK_DOWNLOAD_FAILED,
           "Không tải được tài nguyên. Kiểm tra Wi-Fi rồi thử lại; phần đã tải được giữ lại.");
      return false;
    }
    if (file.sha256 && !fileMatchesSha256(part.c_str(), file.sha256)) {
      LOG_ERR(TAG, "Checksum mismatch: %s", file.destPath.c_str());
      Storage.remove(part.c_str());
      rebuildRows();
      fail(StrId::STR_APPSTORE_PACK_CHECKSUM_FAILED,
           "Tệp tải về bị lỗi (sai mã kiểm tra). Vui lòng thử lại.");
      return false;
    }
    Storage.remove(file.destPath.c_str());
    if (!Storage.rename(part.c_str(), file.destPath.c_str())) {
      Storage.remove(part.c_str());
      rebuildRows();
      fail(StrId::STR_APPSTORE_PACK_WRITE_FAILED,
           "Không ghi được tệp lên thẻ nhớ. Kiểm tra thẻ rồi thử lại.");
      return false;
    }
    done += file.size;
    downloadProgress = done;
  }

  downloading = false;
  return true;
}

void AppStoreActivity::executeResourceDownload(const StoreItem& item) {
  const ResourcePack& pack = *item.resources;
  std::vector<PackFileSpec> specs;
  specs.reserve(pack.count);
  for (size_t i = 0; i < pack.count; ++i) {
    const ResourceFile& f = pack.files[i];
    specs.push_back({f.path, std::string(kResourceReleaseUrl) + f.asset, f.size, f.sha256, resourceFilePresent(f)});
  }
  if (!downloadPackFiles(specs, pack.totalBytes)) return;

  if (isBatchActive()) {
    ++updateOk;
    startNextUpdate();
    return;
  }
  haptic_feedback::touchAction();
  rebuildRows();
  char msg[160];
  snprintf(msg, sizeof(msg), storeTr(StrId::STR_APPSTORE_RESOURCE_INSTALLED_FORMAT, "Đã cài %s vào %s."),
           displayName(item), pack.folder);
  showNotice(storeTr(StrId::STR_INSTALLED, "Đã cài đặt"), msg);
}

void AppStoreActivity::executeDictDownload() {
  if (selectedCatalogIndex < 0 || selectedCatalogIndex >= static_cast<int>(dictCatalog_.entries.size())) {
    downloading = false;
    requestUpdate();
    return;
  }
  const RemoteDictEntry& entry = dictCatalog_.entries[selectedCatalogIndex];
  const std::string dir = DictionaryCatalog::installDir(entry);
  std::vector<PackFileSpec> specs;
  specs.reserve(entry.files.size());
  for (const auto& f : entry.files) {
    specs.push_back(
        {dir + "/" + f.name, dictCatalog_.baseUrl + f.asset, f.size, f.sha256, DictionaryCatalog::filePresent(entry, f)});
  }
  if (!downloadPackFiles(specs, entry.sizeBytes)) return;

  haptic_feedback::touchAction();
  rebuildRows();
  char msg[192];
  snprintf(msg, sizeof(msg),
           storeTr(StrId::STR_APPSTORE_DICT_INSTALLED_FORMAT,
                   "Đã cài %s. Chọn trong Cài đặt > Đọc sách > Định nghĩa từ / Dịch từ."),
           dictDisplayName(entry));
  showNotice(storeTr(StrId::STR_INSTALLED, "Đã cài đặt"), msg);
}
