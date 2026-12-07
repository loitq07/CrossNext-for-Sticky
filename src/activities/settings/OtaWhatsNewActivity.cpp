#include "OtaWhatsNewActivity.h"

#include <BoardConfig.h>
#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>
#include <WhatsNewJsonParser.h>

#include <algorithm>
#include <cstdio>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "apps_local/ui/LightUi.h"
#include "apps_local/ui/PageIndicator.h"
#include "apps_local/ui/PixelMenuTheme.h"
#include "components/UITheme.h"
#include "network/HttpDownloader.h"
#include "network/ReleaseSources.h"

namespace fui = freeink::ui;

namespace {
constexpr fui::ActionId ACTION_PREV = 1;
constexpr fui::ActionId ACTION_NEXT = 2;
constexpr fui::ActionId ACTION_UPDATE = 3;
constexpr int kFooterHeight = 44;
constexpr int kFooterGap = 10;

bool useVietnameseCopy() {
  return I18N.getLanguage() == Language::VI || SETTINGS.language == static_cast<uint8_t>(Language::VI);
}
}  // namespace

OtaWhatsNewActivity::OtaWhatsNewActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                         std::string targetVersion, const bool includePrereleases)
    : Activity("OtaWhatsNew", renderer, mappedInput),
      UiAppHost(renderer),
      targetVersion(std::move(targetVersion)),
      includePrereleases(includePrereleases) {}

void OtaWhatsNewActivity::onEnter() {
  Activity::onEnter();
  headerSubtitle = std::string("v") + CROSSPOINT_VERSION + " -> v" + targetVersion;

  resetUi();
  for (const auto action : {ACTION_PREV, ACTION_NEXT, ACTION_UPDATE}) {
    app.on(action, &OtaWhatsNewActivity::actionTrampoline, this);
  }
  app.setScreen(&OtaWhatsNewActivity::buildScreen, this);

  loading = true;
  requestUpdateAndWait();

  loadChangelog();
  loading = false;
  requestUpdate();
}

void OtaWhatsNewActivity::loadChangelog() {
  bodyText.clear();
  currentPage = 0;
  totalPages = 1;

  auto parser = makeUniqueNoThrow<WhatsNewJsonParser>();
  if (!parser) {
    LOG_ERR("OTA", "OOM: whatsnew parser");
    bodyText = useVietnameseCopy() ? "Không đủ bộ nhớ để tải ghi chú cập nhật."
                                   : "Out of memory loading release notes.";
    return;
  }

  const bool isVi = useVietnameseCopy();
  parser->setVersionRange(CROSSPOINT_VERSION, targetVersion.c_str());
  parser->setIncludePrereleases(includePrereleases);
  parser->setPreferVietnamese(isVi);

  const bool fetched = HttpDownloader::fetchUrl(release_sources::kWhatsNewUrl,
                                                [&parser](const uint8_t* data, const size_t len) {
                                                  parser->feed(reinterpret_cast<const char*>(data), len);
                                                  return true;
                                                });

  if (!fetched || parser->hasError()) {
    LOG_INF("OTA", "Failed to load whatsnew.json (fetched=%d, err=%d)", fetched ? 1 : 0, parser->hasError() ? 1 : 0);
    bodyText = isVi ? "Không thể tải ghi chú cập nhật từ máy chủ.\nBạn vẫn có thể bấm Cập nhật hoặc quay lại."
                    : "Unable to download release notes right now.\nYou can still tap Update or go back.";
    return;
  }

  bodyText = parser->formatText();
  if (bodyText.empty()) {
    bodyText = std::string("v") + targetVersion + "\n\n" +
               (isVi ? "Chưa có ghi chú chi tiết cho phiên bản này."
                     : "No detailed release notes are listed for this update yet.");
  }
}

void OtaWhatsNewActivity::actionTrampoline(const fui::ActionEvent& event, void* context) {
  auto& self = *static_cast<OtaWhatsNewActivity*>(context);
  self.app.clearTapFlash();
  switch (event.action) {
    case ACTION_PREV:
      self.turnPage(-1);
      break;
    case ACTION_NEXT:
      self.turnPage(1);
      break;
    case ACTION_UPDATE:
      self.dismiss(true);
      break;
  }
}

void OtaWhatsNewActivity::turnPage(const int delta) {
  if (loading || totalPages <= 1) return;
  const int next = std::clamp(currentPage + delta, 0, totalPages - 1);
  if (next == currentPage) return;
  currentPage = next;
  requestUpdate();
}

void OtaWhatsNewActivity::dismiss(const bool startUpdate) {
  ActivityResult res;
  res.isCancelled = !startUpdate;
  setResult(std::move(res));
  finish();
}

void OtaWhatsNewActivity::loop() {
  if (loading) return;

  const auto routed = routeTouch(mappedInput);
  if (routed) return;

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    dismiss(false);
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    dismiss(true);
    return;
  }

  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Left) {
    turnPage(1);
    return;
  }
  if (swipe == MappedInputManager::SwipeDir::Right) {
    turnPage(-1);
    return;
  }

  buttonNavigator.onNext([this] { turnPage(1); });
  buttonNavigator.onPrevious([this] { turnPage(-1); });
}

void OtaWhatsNewActivity::render(RenderLock&&) {
  renderer.clearScreen();
  pixelui::drawHeader(renderer, tr(STR_WHATS_NEW), I18N.getLanguage() != Language::EN || useVietnameseCopy(),
                      headerSubtitle.c_str());
  renderUi();

  if (!mappedInput.hasTouch()) {
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_UPDATE), totalPages > 1 ? tr(STR_DIR_UP) : "",
                                              totalPages > 1 ? tr(STR_DIR_DOWN) : "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }
  renderer.displayBuffer();
}

void OtaWhatsNewActivity::buildScreen(UiScreen& screen, void* context) {
  auto& self = *static_cast<OtaWhatsNewActivity*>(context);
  pixelui::FontScope fonts(self.uiTarget, self.renderer,
                           I18N.getLanguage() != Language::EN || useVietnameseCopy());

  const auto& metrics = UITheme::getInstance().getMetrics();
  const int bottomReserve = self.mappedInput.hasTouch() ? 0 : metrics.buttonHintsHeight;
  pixelui::begin(screen, bottomReserve);

  const auto body = screen.body();
  if (self.loading) {
    pixelui::text(screen.target(), body, tr(STR_LOADING), pixelui::kBody, fui::Color::Black, fui::TextAlign::Center);
    return;
  }

  const bool showFooterBar = self.mappedInput.hasTouch() || self.totalPages > 1;
  const int contentHeight =
      showFooterBar ? std::max(0, static_cast<int>(body.height) - kFooterHeight - kFooterGap) : body.height;
  const auto contentRect = fui::makeRect(body.x, body.y, body.width, contentHeight);

  // Font slot 4 is bound to toybox::kLibraryFontId by pixelui::FontScope, which
  // carries fallback glyphs for Vietnamese and compact line height for lists/prose.
  constexpr fui::FontId kBodyFontSlot = 4;
  self.totalPages = pagedtext::draw(screen.target(), contentRect, self.bodyText.c_str(), kBodyFontSlot,
                                    self.currentPage, self.pageWork, nullptr, pagedtext::Alignment::Left,
                                    pagedtext::Source::InvalidateOnChange);
  self.currentPage = std::clamp(self.currentPage, 0, std::max(0, self.totalPages - 1));

  if (!showFooterBar) return;

  const auto footer = fui::makeRect(body.x, body.bottom() - kFooterHeight, body.width, kFooterHeight);
  const int pagerWidth = self.totalPages > 1 ? std::min(190, static_cast<int>(footer.width) / 2) : 0;

  if (self.totalPages > 1) {
    const auto pagerBand = fui::makeRect(footer.x, footer.y, pagerWidth, footer.height);
    pageui::build(screen, pagerBand, self.currentPage + 1, self.totalPages, ACTION_PREV, 0, ACTION_NEXT, 0,
                  pixelui::kSmall, 40);
  }

  if (self.mappedInput.hasTouch()) {
    const char* updateLabel = tr(STR_UPDATE);
    fui::TextStyle btnStyle;
    btnStyle.font = pixelui::kSmall;
    const int avail = pagerWidth > 0 ? std::max(80, static_cast<int>(footer.width) - pagerWidth - kFooterGap)
                                     : static_cast<int>(footer.width);
    const int measured = screen.target().measureText(pixelui::kSmall, updateLabel, btnStyle).width;
    const int btnWidth = std::clamp(measured + 32, std::min(120, avail), avail);
    const int btnX = pagerWidth > 0 ? footer.right() - btnWidth : footer.x + (footer.width - btnWidth) / 2;
    const int btnH = 40;
    const int btnY = footer.y + (footer.height - btnH) / 2;
    const auto updateBtn = fui::makeRect(btnX, btnY, btnWidth, btnH);

    const auto black = fui::Paint::solid(fui::Color::Black);
    lightui::surface(screen.target(), updateBtn, black);
    lightui::outline(screen.target(), updateBtn, black, pixelui::kBorder);
    pixelui::text(screen.target(), updateBtn, updateLabel, pixelui::kSmall, fui::Color::White, fui::TextAlign::Center,
                  true);
    screen.frame().hit(updateBtn, ACTION_UPDATE, 0, fui::InputTouch);
  }
}
