#include "XtcReaderActivity.h"

#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Memory.h>

#include <algorithm>
#include <iterator>

#include "CrossPointSettings.h"
#include "ProgressFile.h"
#include "ReaderActivity.h"
#include "ReaderUtils.h"
#include "XtcPageView.h"
#include "XtcReaderChapterSelectionActivity.h"
#include "apps_local/bookprep/OpenedBookPreparationActivity.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "util/BookProgress.h"

void XtcReaderActivity::openTextSettings() {
  ensureCompletionStatus();
  if (!xtc || isAtEndOfBook() || pageSettings) return;
  RenderLock lock;
  readingPace.pause();
  pageSettings = makeUniqueNoThrow<ReaderToolbarUi>(renderer);
  if (!pageSettings) {
    LOG_ERR("XTR", "OOM: page sheet");
    return;
  }
  toolbarOpen = true;
  scrubOrigin = {};
  scrubPreviewPermille = -1;
  scrubPreviewActive = false;
  overlayPageStored = renderer.storeBwBuffer();
  settingsTab = xtc->getBitDepth() == 1 && !SETTINGS.readerBars.customized ? 1 : 3;
  pageSettings->begin();
  renderPageSettings();
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

int XtcReaderActivity::currentBookPermille() const {
  if (!xtc || xtc->getPageCount() <= 1) return 0;
  const uint32_t last = xtc->getPageCount() - 1;
  const uint32_t clamped = std::min(currentPage, last);
  return static_cast<int>((static_cast<uint64_t>(clamped) * 1000) / last);
}

std::string XtcReaderActivity::chapterTitleForPage(const uint32_t page) const {
  if (!xtc) return "";
  if (xtc->hasChapters()) {
    const auto& chapters = xtc->getChapters();
    const auto it = std::find_if(chapters.begin(), chapters.end(), [page](const xtc::ChapterInfo& ch) {
      return page >= ch.startPage && page <= ch.endPage;
    });
    if (it != chapters.end()) {
      return it->name.empty() ? std::string(tr(STR_UNNAMED)) : it->name;
    }
  }
  return xtc->getTitle();
}

void XtcReaderActivity::captureScrubOrigin() {
  if (scrubOrigin.active) return;
  scrubOrigin.active = true;
  scrubOrigin.page = currentPage;
  scrubOrigin.permille = currentBookPermille();
}

void XtcReaderActivity::restoreScrubOrigin() {
  if (!scrubOrigin.active) return;
  const uint32_t target = scrubOrigin.page;
  scrubOrigin = {};
  scrubPreviewPermille = -1;
  scrubPreviewActive = false;
  currentPage = target;
  requestUpdate();
}

void XtcReaderActivity::closePageSettings() {
  RenderLock lock;
  pageSettings.reset();
  toolbarOpen = false;
  scrubOrigin = {};
  scrubPreviewPermille = -1;
  scrubPreviewActive = false;
  if (overlayPageStored) {
    renderer.discardStoredBwBuffer();
    overlayPageStored = false;
  }
  requestUpdate();
}

void XtcReaderActivity::renderPageSettings() {
  if (!pageSettings) return;
  if (toolbarOpen) {
    const uint32_t pageCount = std::max<uint32_t>(1, xtc->getPageCount());
    const bool previewing = scrubPreviewActive && scrubPreviewPermille >= 0;
    if (scrubOrigin.active && !previewing && currentPage == scrubOrigin.page) {
      scrubOrigin = {};
    }
    const int displayPermille = previewing ? scrubPreviewPermille : currentBookPermille();
    const uint32_t displayPage =
        previewing ? (pageCount > 1
                          ? static_cast<uint32_t>((static_cast<uint64_t>(displayPermille) * (pageCount - 1) + 500) / 1000)
                          : 0)
                   : std::min(currentPage, pageCount - 1);
    const std::string chapterTitle = chapterTitleForPage(displayPage);
    char pageInfoBuf[48];
    std::snprintf(pageInfoBuf, sizeof(pageInfoBuf), tr(STR_READER_PAGE_OF_TOTAL), static_cast<int>(displayPage + 1),
                  static_cast<int>(pageCount));
    char backToBuf[48]{};
    if (scrubOrigin.active) {
      std::snprintf(backToBuf, sizeof(backToBuf), tr(STR_READER_BACK_TO_PAGE), static_cast<int>(scrubOrigin.page + 1));
    }

    auto& model = overlayModel;
    model = {};
    model.textSheet = false;
    model.panel = false;
    model.chapterTitle = chapterTitle.c_str();
    model.pageInfo = pageInfoBuf;
    model.backToLabel = scrubOrigin.active ? backToBuf : nullptr;
    model.progressPermille = displayPermille;
    model.originPermille = scrubOrigin.active ? scrubOrigin.permille : -1;
    model.activeTool = -1;
    model.prevChapterEnabled = currentPage > 0;
    model.nextChapterEnabled = currentPage + 1 < pageCount;
    model.contentsAvailable = xtc->hasChapters() && !xtc->getChapters().empty();
    model.searchAvailable = false;
    pageSettings->setModel(model);
    pageSettings->render();
    return;
  }
  static constexpr StrId positions[] = {StrId::STR_HIDE, StrId::STR_BOTTOM, StrId::STR_TOP};
  static constexpr StrId refresh[] = {StrId::STR_PAGES_1,  StrId::STR_PAGES_5,  StrId::STR_PAGES_10,
                                      StrId::STR_PAGES_15, StrId::STR_PAGES_30, StrId::STR_NEVER};
  static_assert(std::size(refresh) == CrossPointSettings::REFRESH_FREQUENCY_COUNT);
  auto& model = overlayModel;
  model = {};
  model.textSheet = true;
  auto& text = model.text;
  text.fixed = true;
  text.statusAvailable = xtc && xtc->getBitDepth() == 1 && !SETTINGS.readerBars.customized;
  text.tab = settingsTab;
  text.contentsAvailable = !xtc->getChapters().empty();
  text.listContext = this;
  text.listPage = settingsPage;
  text.listCount = settingsTab == 2 ? xtc->getChapters().size() : 2;
  text.listLabel = [](const void* context, int n, char* out, size_t size) {
    const auto* self = static_cast<const XtcReaderActivity*>(context);
    std::snprintf(out, size, "%s",
                  self->settingsTab == 2 ? self->xtc->getChapters()[n].name.c_str()
                  : n == 0               ? tr(STR_REFRESH_FREQ)
                                         : I18N.get(self->completionMenuLabelId()));
  };
  text.listCheck = [](const void* context, int n) {
    const auto* self = static_cast<const XtcReaderActivity*>(context);
    (void)self;
    (void)n;
    return -1;
  };
  text.listValue = [](const void* context, int n, char* out, size_t size) {
    const auto* self = static_cast<const XtcReaderActivity*>(context);
    if (self->settingsTab == 3 && n == 0) std::snprintf(out, size, "%s", self->overlayModel.text.refresh);
  };
  text.placement = I18N.get(positions[SETTINGS.xtcStatusBarMode % 3]);
  text.refresh = I18N.get(refresh[SETTINGS.refreshFrequency % CrossPointSettings::REFRESH_FREQUENCY_COUNT]);
  text.percentage = SETTINGS.statusBarBookProgressPercentage;
  text.night = SETTINGS.screenInverted;
  pageSettings->setModel(model);
  pageSettings->render();
}

bool XtcReaderActivity::loadBook() {
  auto loadedXtc = makeUniqueNoThrow<Xtc>(bookPath, "/.crosspoint", SETTINGS.xtcCoverRotation != 0);
  if (!loadedXtc) {
    LOG_ERR("XTR", "Failed to allocate XTC object");
    return false;
  }
  if (!loadedXtc->load()) {
    LOG_ERR("XTR", "Failed to load XTC");
    return false;
  }
  xtc = std::move(loadedXtc);
  xtc->setupCacheDir();
  loadProgress();
  if (SETTINGS.prepareBookOnOpen) {
    if (auto preparation = bookprep::onOpen(renderer, mappedInput, xtc))
      startActivityForResult(std::move(preparation), [this](const ActivityResult&) { requestUpdate(); });
  }
  return true;
}

void XtcReaderActivity::openChapterSelection() {
  if (xtc && xtc->hasChapters() && !xtc->getChapters().empty()) {
    const auto origin = currentPage;
    startActivityForResult(std::make_unique<XtcReaderChapterSelectionActivity>(renderer, mappedInput, xtc, currentPage),
                           [this, origin](const ActivityResult& result) {
                             if (!result.isCancelled) {
                               RenderLock lock;
                               rememberContentsPosition({0, origin});
                               currentPage = std::get<PageResult>(result.data).page;
                               requestUpdate();
                             }
                           });
  }
}

bool XtcReaderActivity::handleFormatInput() {
  if (!xtc) {
    return false;
  }

  if (pageSettings) {
    const auto routed = pageSettings->route(mappedInput);
    if (toolbarOpen) {
      const uint32_t pageCount = std::max<uint32_t>(1, xtc->getPageCount());
      if (routed.event == ReaderToolbarUi::Event::Home) {
        if (routed.routed) haptic_feedback::touchAction();
        RenderLock lock;
        pageSettings.reset();
        toolbarOpen = false;
        scrubOrigin = {};
        if (overlayPageStored) {
          renderer.discardStoredBwBuffer();
          overlayPageStored = false;
        }
        saveProgress();
        onGoHome();
        return true;
      }
      if (routed.event == ReaderToolbarUi::Event::Dismiss ||
          mappedInput.wasReleased(MappedInputManager::Button::Back) ||
          mappedInput.wasSwipe() == MappedInputManager::SwipeDir::Down) {
        closePageSettings();
        return true;
      }
      if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
        RenderLock lock;
        toolbarOpen = false;
        settingsTab = xtc->getBitDepth() == 1 && !SETTINGS.readerBars.customized ? 1 : 3;
        settingsPage = 0;
        if (overlayPageStored) renderer.copyStoredBwBuffer();
        pageSettings->begin();
        renderPageSettings();
        renderer.displayBuffer(HalDisplay::FAST_REFRESH);
        return true;
      }
      if (routed.event == ReaderToolbarUi::Event::BackToOrigin) {
        restoreScrubOrigin();
        return true;
      }
      if (routed.event == ReaderToolbarUi::Event::PrevChapter || routed.event == ReaderToolbarUi::Event::NextChapter) {
        const bool forward = routed.event == ReaderToolbarUi::Event::NextChapter;
        uint32_t target = currentPage;
        if (xtc->hasChapters() && !xtc->getChapters().empty()) {
          const auto& chapters = xtc->getChapters();
          int idx = -1;
          for (size_t i = 0; i < chapters.size(); ++i) {
            if (currentPage >= chapters[i].startPage && currentPage <= chapters[i].endPage) {
              idx = static_cast<int>(i);
              break;
            }
          }
          if (forward) {
            if (idx >= 0 && idx + 1 < static_cast<int>(chapters.size())) {
              target = chapters[idx + 1].startPage;
            } else {
              for (const auto& ch : chapters) {
                if (ch.startPage > currentPage) {
                  target = ch.startPage;
                  break;
                }
              }
            }
          } else {
            if (idx >= 0 && currentPage > chapters[idx].startPage) {
              target = chapters[idx].startPage;
            } else if (idx > 0) {
              target = chapters[idx - 1].startPage;
            } else {
              target = 0;
            }
          }
        } else {
          const int step = forward ? 10 : -10;
          target = static_cast<uint32_t>(std::clamp(static_cast<int>(currentPage) + step, 0,
                                                    static_cast<int>(pageCount) - 1));
        }
        if (target != currentPage) {
          captureScrubOrigin();
          currentPage = target;
          requestUpdate();
        }
        return true;
      }
      if (routed.event == ReaderToolbarUi::Event::Scrub) {
        if (!routed.scrubCommit) {
          const int p = std::clamp(routed.permille, 0, 1000);
          if (!scrubPreviewActive) {
            scrubPreviewActive = true;
            scrubLastPreviewPermille = currentBookPermille();
            scrubLastPreviewAt = millis();
          }
          if (std::abs(p - scrubLastPreviewPermille) >= 15 && (millis() - scrubLastPreviewAt) >= 120) {
            scrubPreviewPermille = p;
            scrubLastPreviewPermille = p;
            scrubLastPreviewAt = millis();
            RenderLock lock;
            if (overlayPageStored) renderer.copyStoredBwBuffer();
            renderPageSettings();
            renderer.displayBuffer(HalDisplay::FAST_REFRESH);
          }
          return true;
        }
        const bool hadPreview = scrubPreviewPermille >= 0;
        scrubPreviewActive = false;
        scrubPreviewPermille = -1;
        const uint32_t target =
            pageCount > 1
                ? static_cast<uint32_t>((static_cast<uint64_t>(std::clamp(routed.permille, 0, 1000)) * (pageCount - 1) +
                                         500) /
                                        1000)
                : 0;
        if (target != currentPage) {
          captureScrubOrigin();
          currentPage = target;
          requestUpdate();
        } else {
          if (scrubOrigin.active && currentPage == scrubOrigin.page) scrubOrigin = {};
          if (hadPreview) {
            RenderLock lock;
            if (overlayPageStored) renderer.copyStoredBwBuffer();
            renderPageSettings();
            renderer.displayBuffer(HalDisplay::FAST_REFRESH);
          }
        }
        return true;
      }
      if (routed.event == ReaderToolbarUi::Event::Tool) {
        RenderLock lock;
        toolbarOpen = false;
        if (routed.value == 0) {
          settingsTab = 2;
        } else if (routed.value == 1) {
          settingsTab = xtc->getBitDepth() == 1 && !SETTINGS.readerBars.customized ? 1 : 3;
        } else {
          settingsTab = 3;
        }
        settingsPage = 0;
        if (overlayPageStored) renderer.copyStoredBwBuffer();
        pageSettings->begin();
        renderPageSettings();
        renderer.displayBuffer(HalDisplay::FAST_REFRESH);
        return true;
      }
      return true;
    }

    const auto routedTab = routed;
    int swipeStep = 0;
    if (settingsTab == 2 || settingsTab == 3) {
      switch (mappedInput.wasSwipe()) {
        case MappedInputManager::SwipeDir::Left:
          swipeStep = 1;
          break;
        case MappedInputManager::SwipeDir::Right:
          swipeStep = -1;
          break;
        case MappedInputManager::SwipeDir::None:
        case MappedInputManager::SwipeDir::Up:
        case MappedInputManager::SwipeDir::Down:
          break;
      }
    }
    if (routedTab.event == ReaderToolbarUi::Event::Home || (routedTab.event == ReaderToolbarUi::Event::Row && routedTab.value == readertext::GoHome)) {
      if (routedTab.routed) haptic_feedback::touchAction();
      RenderLock lock;
      pageSettings.reset();
      toolbarOpen = false;
      scrubOrigin = {};
      if (overlayPageStored) {
        renderer.discardStoredBwBuffer();
        overlayPageStored = false;
      }
      saveProgress();
      onGoHome();
      return true;
    }
    if (routedTab.event == ReaderToolbarUi::Event::Dismiss ||
        (!swipeStep && mappedInput.wasReleased(MappedInputManager::Button::Back)) ||
        mappedInput.wasReleased(MappedInputManager::Button::Confirm) ||
        mappedInput.wasSwipe() == MappedInputManager::SwipeDir::Down) {
      closePageSettings();
      return true;
    }
    if (routedTab.event == ReaderToolbarUi::Event::Tool) {
      RenderLock lock;
      settingsTab = std::clamp(routedTab.value, 1, 3);
      settingsPage = 0;
      pageSettings->begin();
      renderPageSettings();
      renderer.displayBuffer(HalDisplay::FAST_REFRESH);
      return true;
    }
    if (routedTab.event == ReaderToolbarUi::Event::Row || swipeStep) {
      if (!swipeStep && settingsTab == 3 && routedTab.value == readertext::MorePick + 1) {
        {
          RenderLock lock;
          pageSettings.reset();
          toolbarOpen = false;
          scrubOrigin = {};
          if (overlayPageStored) {
            renderer.discardStoredBwBuffer();
            overlayPageStored = false;
          }
        }
        requestFinishBook();
        return true;
      }
      {
        RenderLock lock;
        int control = routedTab.value;
        if (swipeStep || control == readertext::SheetPrevious || control == readertext::SheetNext) {
          const int count = settingsTab == 2 ? xtc->getChapters().size() : 2;
          const int capacity = readertext::sheetRowsPerPage(pageSettings->uiTarget.deviceContext(), true);
          const int step = swipeStep ? swipeStep : (control == readertext::SheetNext ? 1 : -1);
          const int page = std::clamp(settingsPage + step, 0, std::max(0, (count - 1) / capacity));
          if (page == settingsPage) return true;
          settingsPage = page;
          pageSettings->begin();
          renderPageSettings();
          renderer.displayBuffer(HalDisplay::FAST_REFRESH);
          return true;
        }
        if (settingsTab == 2 && control >= readertext::ChapterPick) {
          const int n = control - readertext::ChapterPick;
          if (n < int(xtc->getChapters().size())) {
            rememberContentsPosition({0, currentPage});
            currentPage = xtc->getChapters()[n].startPage;
            pageSettings.reset();
            requestUpdate();
          }
          return true;
        }
        if (settingsTab == 3 && control >= readertext::MorePick && control < readertext::MorePick + 1)
          control = readertext::Refresh;
        switch (control) {
          case readertext::Placement:
            if (xtc->getBitDepth() != 1) return true;
            SETTINGS.xtcStatusBarMode = (SETTINGS.xtcStatusBarMode + 1) % 3;
            break;
          case readertext::Percentage:
            if (xtc->getBitDepth() != 1) return true;
            SETTINGS.statusBarBookProgressPercentage = !SETTINGS.statusBarBookProgressPercentage;
            if (SETTINGS.statusBarBookProgressPercentage &&
                SETTINGS.xtcStatusBarMode == CrossPointSettings::XTC_STATUS_BAR_HIDE)
              SETTINGS.xtcStatusBarMode = CrossPointSettings::XTC_STATUS_BAR_BOTTOM;
            break;
          case readertext::Night:
            SETTINGS.screenInverted = !SETTINGS.screenInverted;
            renderer.promoteNextRefresh(HalDisplay::FULL_REFRESH);
            break;
          case readertext::Refresh:
            SETTINGS.refreshFrequency = (SETTINGS.refreshFrequency + 1) % CrossPointSettings::REFRESH_FREQUENCY_COUNT;
            break;
          default:
            return true;
        }
      }
      SETTINGS.saveToFile();
      requestUpdate();
    }
    return true;
  }

  // Enter text settings (CrossNext menu) on Confirm release or touch menu gesture
  const bool touchMenu = ReaderUtils::isTouchMenuGesture(renderer, mappedInput);
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm) || touchMenu) {
    if (touchMenu && xtc->hasChapters() && !xtc->getChapters().empty()) haptic_feedback::touchAction();
    openTextSettings();
    return true;
  }
  return false;
}

void XtcReaderActivity::applyInitialOrientation() { ReaderActivity::applyInitialOrientation(); }

void XtcReaderActivity::renderBook() {
  if (!xtc) {
    return;
  }

  renderPage();
  saveProgress();
  if (pageSettings) {
    if (overlayPageStored) {
      renderer.discardStoredBwBuffer();
      overlayPageStored = false;
    }
    overlayPageStored = renderer.storeBwBuffer();
    renderPageSettings();
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}

XtcReaderActivity::StatusBarInfo XtcReaderActivity::getStatusBarInfo() const {
  const auto sb = SETTINGS.statusBarSpec();
  const int bookPageCount = static_cast<int>(xtc->getPageCount());
  const int bookPage = static_cast<int>(currentPage) + 1;
  std::string title = sb.titleMode == CrossPointSettings::STATUS_BAR_TITLE::BOOK_TITLE ? xtc->getTitle() : "";

  if (!xtc->hasChapters()) {
    return StatusBarInfo{bookPage, bookPageCount, std::move(title)};
  }

  const auto& chapters = xtc->getChapters();
  const auto chapterIt = std::find_if(chapters.begin(), chapters.end(), [this](const xtc::ChapterInfo& chapter) {
    return currentPage >= chapter.startPage && currentPage <= chapter.endPage;
  });

  if (chapterIt == chapters.end() || chapterIt->endPage < chapterIt->startPage) {
    return StatusBarInfo{bookPage, bookPageCount, std::move(title)};
  }

  if (sb.titleMode == CrossPointSettings::STATUS_BAR_TITLE::CHAPTER_TITLE) {
    title = chapterIt->name.empty() ? tr(STR_UNNAMED) : chapterIt->name;
  }

  return StatusBarInfo{static_cast<int>(currentPage - chapterIt->startPage) + 1,
                       static_cast<int>(chapterIt->endPage - chapterIt->startPage) + 1, std::move(title)};
}

void XtcReaderActivity::renderStatusBarOverlay(GfxRenderer& renderer, const StatusBarOverlayPosition position) const {
  const auto sb = SETTINGS.statusBarSpec();
  const bool drawBottom = sb.xtcMode == CrossPointSettings::XTC_STATUS_BAR_MODE::XTC_STATUS_BAR_BOTTOM &&
                          position == StatusBarOverlayPosition::Bottom;
  const bool drawTop = sb.xtcMode == CrossPointSettings::XTC_STATUS_BAR_MODE::XTC_STATUS_BAR_TOP &&
                       position == StatusBarOverlayPosition::Top;
  if (!drawBottom && !drawTop) {
    return;
  }

  const int statusBarHeight = UITheme::getInstance().getStatusBarHeight();
  if (statusBarHeight <= 0) {
    return;
  }

  int orientedMarginTop, orientedMarginRight, orientedMarginBottom, orientedMarginLeft;
  renderer.getOrientedViewableTRBL(&orientedMarginTop, &orientedMarginRight, &orientedMarginBottom,
                                   &orientedMarginLeft);

  int clearY;
  int paddingBottom = 0;
  if (position == StatusBarOverlayPosition::Bottom) {
    clearY = renderer.getScreenHeight() - orientedMarginBottom - statusBarHeight - 4;
    if (clearY < 0) {
      clearY = 0;
    }
  } else {
    clearY = orientedMarginTop;
    paddingBottom = renderer.getScreenHeight() - statusBarHeight - orientedMarginBottom - orientedMarginTop - 4;
  }
  const int clearHeight = position == StatusBarOverlayPosition::Bottom
                              ? renderer.getScreenHeight() - orientedMarginBottom - clearY
                              : statusBarHeight + 4;
  if (clearHeight > 0) {
    renderer.fillRect(0, clearY, renderer.getScreenWidth(), clearHeight, false);
  }

  const int pageCount = static_cast<int>(xtc->getPageCount());
  const int displayPage = static_cast<int>(currentPage) + 1;
  const float progress = pageCount > 0 ? (static_cast<float>(displayPage) * 100.0f) / pageCount : 0.0f;
  const auto pageInfo = getStatusBarInfo();
  GUI.drawStatusBar(renderer, progress, pageInfo.currentPage, pageInfo.pageCount, pageInfo.title, paddingBottom);
}

void XtcReaderActivity::renderConfiguredBars() {
  if (SETTINGS.xtcStatusBarMode == CrossPointSettings::XTC_STATUS_BAR_HIDE) return;
  const auto& bars = SETTINGS.readerBars;
  if (!bars.top.hasText() && !bars.bottom.hasText() && !bars.top.progressHeight() && !bars.bottom.progressHeight())
    return;
  readerbars::Data data;
  const bool needsTitle = SETTINGS.readerBars.top.contains(readerbars::Item::Book) ||
                          SETTINGS.readerBars.bottom.contains(readerbars::Item::Book);
  if (needsTitle && !barBookTitleLoaded) {
    readerbars::copyLabel(barBookTitle, xtc->getTitle().c_str());
    barBookTitleLoaded = true;
  }
  data.book = barBookTitle;
  data.page = static_cast<int>(currentPage) + 1;
  data.pages = static_cast<int>(xtc->getPageCount());
  data.percent = data.pages > 0 ? data.page * 100.0f / data.pages : 0;
  uint32_t chapterEnd = 0;
  if (xtc->hasChapters()) {
    const auto& chapters = xtc->getChapters();
    const auto chapter = std::find_if(chapters.begin(), chapters.end(), [this](const xtc::ChapterInfo& item) {
      return currentPage >= item.startPage && currentPage <= item.endPage;
    });
    if (chapter != chapters.end()) {
      data.chapter = chapter->name.c_str();
      data.page = currentPage - chapter->startPage + 1;
      data.pages = chapter->endPage - chapter->startPage + 1;
      chapterEnd =
          static_cast<uint32_t>(uint64_t(chapter->endPage + 1) * readerbars::Pace::UNITS / xtc->getPageCount());
    }
  }
  if (SETTINGS.readerBars.needsPace() && xtc->getPageCount()) {
    pacePosition = static_cast<uint32_t>(uint64_t(currentPage) * readerbars::Pace::UNITS / xtc->getPageCount());
    data.timeBook = readingPace.remaining(pacePosition);
    if (chapterEnd) data.timeChapter = readingPace.remaining(pacePosition, chapterEnd);
  }
  drawConfiguredBars(data);
}

void XtcReaderActivity::renderPage() {
  const uint16_t pageWidth = xtc->getPageWidth();
  const uint16_t pageHeight = xtc->getPageHeight();
  const uint8_t bitDepth = xtc->getBitDepth();

  size_t pageBufferSize;
  if (bitDepth == 2) {
    pageBufferSize = static_cast<size_t>(pageWidth) * ((static_cast<size_t>(pageHeight) + 7) / 8) * 2;
  } else {
    pageBufferSize = ((pageWidth + 7) / 8) * pageHeight;
  }

  auto pageBuffer = makeUniqueNoThrow<uint8_t[]>(pageBufferSize);
  if (!pageBuffer) {
    LOG_ERR("XTR", "Failed to allocate page buffer (%lu bytes)", pageBufferSize);
    renderer.clearScreen();
    renderer.drawCenteredText(UI_12_FONT_ID, 300, tr(STR_MEMORY_ERROR), true, EpdFontFamily::BOLD);
    renderer.displayBuffer();
    return;
  }

  size_t bytesRead = xtc->loadPage(currentPage, pageBuffer.get(), pageBufferSize);
  if (bytesRead == 0) {
    LOG_ERR("XTR", "Failed to load page %lu: bufferSize=%lu bitDepth=%u error=%s", currentPage, pageBufferSize,
            bitDepth, xtc::errorToString(xtc->getLastError()));
    renderer.clearScreen();
    renderer.drawCenteredText(UI_12_FONT_ID, 300, tr(STR_PAGE_LOAD_ERROR), true, EpdFontFamily::BOLD);
    renderer.displayBuffer();
    return;
  }

  renderer.clearScreen();

  int top, right, bottom, left;
  renderer.getOrientedViewableTRBL(&top, &right, &bottom, &left);
  if (bitDepth == 1 && SETTINGS.readerBars.customized &&
      SETTINGS.xtcStatusBarMode != CrossPointSettings::XTC_STATUS_BAR_HIDE) {
    top += UITheme::getReaderTopBarHeight();
    bottom += UITheme::getStatusBarHeight();
  } else if (bitDepth == 1 && !SETTINGS.readerBars.customized) {
    const int statusHeight = UITheme::getInstance().getStatusBarHeight();
    if (statusHeight > 0) {
      const auto placement = SETTINGS.statusBarSpec().xtcMode;
      if (placement == CrossPointSettings::XTC_STATUS_BAR_TOP) top += statusHeight + 4;
      if (placement == CrossPointSettings::XTC_STATUS_BAR_BOTTOM) bottom += statusHeight + 4;
    }
  }
  const auto view = xtcview::fit(pageWidth, pageHeight, renderer.getScreenWidth(), renderer.getScreenHeight(), top,
                                 right, bottom, left);
  auto getPixelValue = [&](int x, int y) {
    return xtcview::pixel(pageBuffer.get(), pageWidth, pageHeight, bitDepth, view.sourceX(x), view.sourceY(y));
  };

  if (bitDepth == 2) {
    const bool overlayGray = renderer.grayscaleCapabilities(HalDisplay::GrayscaleMode::Overlay).supported();
    const bool absoluteGray =
        !overlayGray && renderer.grayscaleCapabilities(HalDisplay::GrayscaleMode::Absolute).supported();
    if (!overlayGray && !absoluteGray) {
      for (int y = 0; y < view.height; ++y) {
        for (int x = 0; x < view.width; ++x) {
          if (getPixelValue(x, y) >= 1) {
            renderer.drawPixel(view.x + x, view.y + y, true);
          }
        }
      }
      renderContentsReturn();
      ReaderUtils::displayWithRefreshCycle(renderer, pagesUntilFullRefresh);
      LOG_DBG("XTR", "Rendered page %lu/%lu (2-bit -> 1-bit fallback)", currentPage + 1, xtc->getPageCount());
      markPageRendered();
      return;
    }

    for (int y = 0; y < view.height; ++y) {
      for (int x = 0; x < view.width; ++x) {
        if (getPixelValue(x, y) >= 1) {
          renderer.drawPixel(view.x + x, view.y + y, true);
        }
      }
    }

    renderContentsReturn();
    if (absoluteGray) {
      const auto baseMode = (pagesUntilFullRefresh <= 1) ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH;
      if (!renderer.displayGrayscaleBase(HalDisplay::GrayscaleMode::Absolute, baseMode)) {
        ReaderUtils::displayWithRefreshCycle(renderer, pagesUntilFullRefresh);
        markPageRendered();
        return;
      }
      pagesUntilFullRefresh = 1;
    } else if (pagesUntilFullRefresh <= 1) {
      // Periodic ghost cleanup: scrub via the normal path, then run the
      // settle flavor of the grayscale base pass (DTM planes are equal after
      // the display sync, so only the gentle reinforcement cells fire).
      // Combined-base panels (Paper Mono) instead defer the base so the gray
      // planes below join it in one waveform.
      if (renderer.grayscaleCapabilities().base == HalDisplay::GrayscaleBase::Combined) {
        renderer.displayGrayscaleBase(HalDisplay::HALF_REFRESH);
      } else {
        renderer.displayBuffer(HalDisplay::HALF_REFRESH);
        renderer.preconditionGrayscale();
      }
      pagesUntilFullRefresh = SETTINGS.getRefreshFrequency();
    } else {
      renderer.displayGrayscaleBase(HalDisplay::FAST_REFRESH);
      pagesUntilFullRefresh--;
    }

    renderer.clearScreen(absoluteGray ? 0xFF : 0x00);
    for (int y = 0; y < view.height; ++y) {
      for (int x = 0; x < view.width; ++x) {
        const uint8_t pv = getPixelValue(x, y);
        if (absoluteGray ? (pv == 2 || pv == 3) : (pv == 1)) {
          renderer.drawPixel(view.x + x, view.y + y, absoluteGray);
        }
      }
    }
    renderContentsReturn(!absoluteGray);
    renderer.copyGrayscaleLsbBuffers();

    renderer.clearScreen(absoluteGray ? 0xFF : 0x00);
    for (int y = 0; y < view.height; ++y) {
      for (int x = 0; x < view.width; ++x) {
        const uint8_t pv = getPixelValue(x, y);
        if (absoluteGray ? (pv == 1 || pv == 3) : (pv == 1 || pv == 2)) {
          renderer.drawPixel(view.x + x, view.y + y, absoluteGray);
        }
      }
    }
    renderContentsReturn(!absoluteGray);
    renderer.copyGrayscaleMsbBuffers();

    renderer.displayGrayBuffer();

    renderer.clearScreen();
    for (int y = 0; y < view.height; ++y) {
      for (int x = 0; x < view.width; ++x) {
        if (getPixelValue(x, y) >= 1) {
          renderer.drawPixel(view.x + x, view.y + y, true);
        }
      }
    }

    renderContentsReturn();
    renderer.cleanupGrayscaleWithFrameBuffer();

    LOG_DBG("XTR", "Rendered page %lu/%lu (2-bit grayscale)", currentPage + 1, xtc->getPageCount());
    markPageRendered();
    return;
  } else {
    for (int y = 0; y < view.height; ++y) {
      for (int x = 0; x < view.width; ++x) {
        if (getPixelValue(x, y)) renderer.drawPixel(view.x + x, view.y + y, true);
      }
    }
  }

  if (SETTINGS.readerBars.customized) {
    renderConfiguredBars();
  } else if (SETTINGS.statusBarSpec().xtcMode == CrossPointSettings::XTC_STATUS_BAR_MODE::XTC_STATUS_BAR_TOP) {
    renderStatusBarOverlay(renderer, StatusBarOverlayPosition::Top);
  } else {
    renderStatusBarOverlay(renderer, StatusBarOverlayPosition::Bottom);
  }

  renderContentsReturn();
  ReaderUtils::displayWithRefreshCycle(renderer, pagesUntilFullRefresh);

  LOG_DBG("XTR", "Rendered page %lu/%lu (%u-bit)", currentPage + 1, xtc->getPageCount(), bitDepth);
  markPageRendered();
}

void XtcReaderActivity::restoreContentsPosition(ContentsPosition position) { currentPage = position.page; }

bool XtcReaderActivity::pageTurn(bool isForward) {
  if (!xtc) return false;
  if (isForward) {
    if (currentPage < xtc->getPageCount()) {
      currentPage++;
      return true;
    }
  } else {
    if (currentPage > 0) {
      currentPage--;
      return true;
    }
  }
  return false;
}

bool XtcReaderActivity::skipPages(int amount) {
  if (!xtc) return false;
  int newPage = static_cast<int>(currentPage) + amount;
  if (newPage < 0) newPage = 0;
  if (newPage > static_cast<int>(xtc->getPageCount())) newPage = static_cast<int>(xtc->getPageCount());
  if (newPage != static_cast<int>(currentPage)) {
    currentPage = static_cast<uint32_t>(newPage);
    return true;
  }
  return false;
}

bool XtcReaderActivity::isAtEndOfBook() const { return xtc && currentPage >= xtc->getPageCount(); }

bool XtcReaderActivity::saveFinishedPosition() {
  if (!xtc || !xtc->getPageCount()) return false;
  const uint32_t page = xtc->getPageCount();
  uint8_t data[4];
  for (int n = 0; n < 4; ++n) data[n] = static_cast<uint8_t>(page >> (8 * n));
  if (!ProgressFile::writeAtomic(xtc->getCachePath(), data, sizeof(data))) return false;
  publishBookProgress(bookPath, 100);
  currentPage = lastSavedPage = page;
  pageSettings.reset();
  toolbarOpen = false;
  scrubOrigin = {};
  if (overlayPageStored) {
    renderer.discardStoredBwBuffer();
    overlayPageStored = false;
  }
  return true;
}

void XtcReaderActivity::onReturnFromEndOfBook() {
  if (xtc && xtc->getPageCount() > 0) {
    currentPage = xtc->getPageCount() - 1;
  } else {
    currentPage = 0;
  }
}

void XtcReaderActivity::saveProgress() const {
  if (!xtc || currentPage == lastSavedPage) return;
  uint8_t data[4];
  data[0] = currentPage & 0xFF;
  data[1] = (currentPage >> 8) & 0xFF;
  data[2] = (currentPage >> 16) & 0xFF;
  data[3] = (currentPage >> 24) & 0xFF;
  if (!ProgressFile::writeAtomic(xtc->getCachePath(), data, sizeof(data))) {
    LOG_ERR("XTC", "Failed to save progress: page %lu", currentPage);
  } else {
    lastSavedPage = currentPage;
    publishBookProgress(bookPath, std::clamp<int>(xtc->calculateProgress(currentPage), 0, 100));
  }
}

void XtcReaderActivity::loadProgress() {
  if (!xtc) return;
  HalFile f;
  if (Storage.openFileForRead("XTC", xtc->getCachePath() + "/progress.bin", f)) {
    uint8_t data[4];
    if (f.read(data, 4) == 4) {
      currentPage = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
      if (currentPage > xtc->getPageCount() && xtc->getPageCount() > 0) {
        currentPage = xtc->getPageCount() - 1;
      }
      LOG_DBG("XTC", "Loaded progress: page %lu/%lu", currentPage + 1, xtc->getPageCount());
    }
  }
}

ScreenshotInfo XtcReaderActivity::getScreenshotInfo() const {
  ScreenshotInfo info;
  info.readerType = ScreenshotInfo::ReaderType::Xtc;
  if (xtc) {
    const std::string t = xtc->getTitle();
    snprintf(info.title, sizeof(info.title), "%s", t.c_str());
    const uint32_t pageCount = xtc->getPageCount();
    info.totalPages = pageCount;
    uint32_t clampedPage = (pageCount > 0 && currentPage >= pageCount) ? pageCount - 1 : currentPage;
    info.progressPercent = isAtEndOfBook() ? 100 : pageCount > 0 ? xtc->calculateProgress(clampedPage) : 0;
    info.currentPage = static_cast<int>(clampedPage) + 1;
  } else {
    info.currentPage = currentPage + 1;
  }
  return info;
}
