#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../../activities/UiListActivity.h"
#include "../../components/OptionPopup.h"
#include "AppStoreCatalog.h"
#include "DictionaryCatalog.h"

// App Store built on the shared list host (same chrome as Settings), with a
// top category dropdown selector so full category labels stay readable on
// narrow screens.
class AppStoreActivity final : public UiListActivity {
 public:
  explicit AppStoreActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  ~AppStoreActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  // The store opened straight into "update everything": after a firmware
  // update (from Home, once per firmware build) or when a module built for
  // another firmware is opened from the shelf. fromShelf picks how it leaves.
  static std::unique_ptr<Activity> createUpdater(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                 bool fromShelf);

  // Installed native modules built for another firmware (reads file trailers).
  static int outdatedCount();
  // True once per firmware build when modules need updating; marks it asked.
  static bool takeBootPrompt();

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

  bool preventAutoSleep() override;
  bool skipLoopDelay() override;

 private:
  // Follow-up work chosen inside a popup callback. Deferred to loop() because a
  // popup cannot safely re-open itself from inside its own callback.
  enum class PendingAction : uint8_t {
    None,
    Open,
    ConfirmDelete,
    Delete,
    WifiSetup,
    UpdateAll,
    DownloadAll,
    Finish,
    Reinstall
  };
  enum class BatchKind : uint8_t { None, UpdateAll, DownloadAll };
  enum class FocusZone : uint8_t { Dropdown, LangFilter, List, DownloadAll };
  static constexpr freeink::ui::ActionId ACTION_CATEGORY = ACTION_USER;
  static constexpr freeink::ui::ActionId ACTION_DOWNLOAD_ALL = ACTION_USER + 1;
  static constexpr freeink::ui::ActionId ACTION_DICT_LANG = ACTION_USER + 2;
  static constexpr int kCategoryCount = static_cast<int>(StoreCategory::Count);

  // --- UiListActivity contract ---
  int listCount() const override { return static_cast<int>(rows_.size()); }
  freeink::ui::ListNav& activeNav() override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  void onRowAction(const freeink::ui::ActionEvent& event) override;
  void navigateButtons() override;
  void drawChrome() override;
  bool handleButtons() override;
  bool handleCustomInput() override;

  static void categoryActionTrampoline(const freeink::ui::ActionEvent& event, void* user);
  static void dictLangActionTrampoline(const freeink::ui::ActionEvent& event, void* user);
  static void downloadAllActionTrampoline(const freeink::ui::ActionEvent& event, void* user);
  const char* categoryLabel(StoreCategory category) const;
  bool hasDictLangFilter() const;
  void updateDictLangLabel();
  void openCategoryPicker();
  void openDictLangPicker();
  void promptDownloadAll();
  void startDownloadAll();
  bool isBatchActive() const { return batchKind != BatchKind::None; }

  void rebuildRows();
  void selectCategory(StoreCategory category);
  void showNotice(const char* title, const char* message);
  void showItemActions(int catalogIndex);
  void showDictActions(int dictIndex);
  void runPendingAction();
  void drawDownloadPopup();

  void startUpdateAll();
  void startNextUpdate();
  void finishUpdates();
  void leave();
  void showUpdatePrompt();

  struct PackFileSpec {
    std::string destPath;
    std::string url;
    uint32_t size = 0;
    const uint8_t* sha256 = nullptr;
    bool present = false;
  };
  bool downloadPackFiles(const std::vector<PackFileSpec>& files, uint64_t totalBytes);

  void executeDownload();
  void executeResourceDownload(const StoreItem& item);
  void executeDictDownload();
  void refreshDictCatalog(bool silentIfCached = false);
  void checkWifiAndDownload(int catalogIndex);
  void checkWifiAndDownloadDict(int dictIndex);
  void beginDownload(int catalogIndex);
  void beginDictDownload(int dictIndex);
  void launchWifiSetup();

  bool isItemInstalled(const StoreItem& item) const;
  bool languagePackInstalled(const StoreItem& item);
  std::string getInstalledPath(const StoreItem& item) const;
  const char* displayName(const StoreItem& item) const;
  const char* dictDisplayName(const RemoteDictEntry& entry) const;

  // Updater / batch download mode and queue.
  bool updaterMode = false;
  bool exitViaShelf = true;
  BatchKind batchKind = BatchKind::None;
  std::vector<int> updateQueue;
  int updateTotal = 0;
  int updateOk = 0;
  int updateFailed = 0;
  std::string updateAllLabel_;
  int downloadAllCount_ = 0;
  uint64_t downloadAllBytes_ = 0;
  std::string downloadAllLabel_;
  FocusZone focusZone_ = FocusZone::List;
  std::vector<freeink::ui::ListNav> categoryNavs_;
  freeink::ui::ButtonProps downloadAllBtn_{};

  StoreCategory currentCategory = StoreCategory::All;
  int selectedCatalogIndex = -1;
  bool selectedIsDict_ = false;
  bool dictRefreshPending_ = false;
  std::string selectedDictLang_;
  std::string dictLangLabelBuf_;
  PendingAction pendingAction = PendingAction::None;
  OptionPopup optionPopup;
  DictionaryCatalog dictCatalog_;

  // Rows of the active tab: catalog index, cached install state, and the
  // strings the ListItems point into (rebuilt only when the tab or an install
  // state changes, never per frame).
  struct Row {
    int catalogIndex = 0;  // -1: "update all", -2: "refresh/connect dictionary catalog"
    bool isDict = false;   // true: catalogIndex indexes dictCatalog_.entries
    bool installed = false;
    bool outdated = false;  // a native module built for another firmware
  };
  std::vector<Row> rows_;
  std::vector<freeink::ui::ListItem> rowItems_;

  // Download state
  bool downloading = false;
  uint64_t downloadProgress = 0;
  uint64_t downloadTotal = 0;
  int lastRenderedPercent = -1;
  unsigned long lastProgressUpdateMs = 0;
  bool cancelDownload = false;
  bool startDownloadPending = false;
};
