#include "PocketPlayActivity.h"

#include <FreeInkUI.h>

#include <cstring>

#include "../../../CrossPointSettings.h"
#include "../../../components/HeaderBackTapTarget.h"
#include "../../../components/UITheme.h"
#include "../../Shelf.h"
#include "../core/graphics.h"
#include "../core/storage.h"
#include "../ui/ui.h"

namespace pocketplay {

namespace {
constexpr uint8_t kPeriodicHalfRefreshInterval = 12;
}

PocketPlayActivity::PocketPlayActivity(Game& game, GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity(game.name(), renderer, mappedInput), game_(game) {}

PocketPlayActivity::~PocketPlayActivity() {
  if (wasLandscape_) {
    renderer.setOrientation(GfxRenderer::Orientation::Portrait);
    setOrientation(Orientation::Portrait);
  }
}

bool PocketPlayActivity::allowsEdgeBack() const {
  return std::strcmp(game_.name(), "SOKOBAN") != 0;
}

void PocketPlayActivity::updateHeaderBackTarget() {
  int viewTop = 0, viewRight = 0, viewBottom = 0, viewLeft = 0;
  renderer.getOrientedViewableTRBL(&viewTop, &viewRight, &viewBottom, &viewLeft);
  (void)viewRight;
  (void)viewBottom;
  const int bandHeight = wasLandscape_ ? ui::LANDSCAPE_BAND_HEIGHT : ui::BAND_HEIGHT;
  HeaderBackTapTarget::set(viewLeft, viewTop, 80, bandHeight);
}

void PocketPlayActivity::onEnter() {
  Activity::onEnter();
  storage::begin();
  game_.open();
  wasLandscape_ = game_.landscape();
  if (wasLandscape_) {
    renderer.setOrientation(GfxRenderer::Orientation::LandscapeCounterClockwise);
    setOrientation(Orientation::Landscape);
  } else {
    renderer.setOrientation(GfxRenderer::Orientation::Portrait);
    setOrientation(Orientation::Portrait);
  }
  updateHeaderBackTarget();
  dirty_ = true;
  fullRefresh_ = true;
  fastRefreshCount_ = 0;
  requestUpdate();
}

void PocketPlayActivity::onExit() {
  HeaderBackTapTarget::clear();
  game_.retrySave();
  if (wasLandscape_) {
    renderer.setOrientation(GfxRenderer::Orientation::Portrait);
    setOrientation(Orientation::Portrait);
  }
  Activity::onExit();
}

void PocketPlayActivity::prepareForSleep() {
  game_.retrySave();
}

void PocketPlayActivity::applyResult(Game::TapResult res) {
  switch (res) {
    case Game::TapResult::Nothing:
      break;
    case Game::TapResult::Redraw:
      dirty_ = true;
      requestUpdate();
      break;
    case Game::TapResult::RedrawFull:
      dirty_ = true;
      fullRefresh_ = true;
      requestUpdate();
      break;
    case Game::TapResult::Leave:
      game_.retrySave();
      shelf::leave(renderer, mappedInput);
      break;
    case Game::TapResult::OpenWifi:
      // Offline games ignore or request redraw
      dirty_ = true;
      requestUpdate();
      break;
  }
}

void PocketPlayActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    game_.retrySave();
    shelf::leave(renderer, mappedInput);
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    applyResult(game_.onUpPressed());
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    applyResult(game_.onDownPressed());
    return;
  }

  int tapX = 0, tapY = 0;
  if (game_.usesHold()) {
    if (mappedInput.wasScreenTouchPressed(tapX, tapY)) {
      applyResult(game_.onPress(tapX, tapY));
    }
    if (mappedInput.wasScreenLongPress(tapX, tapY)) {
      applyResult(game_.onHold(tapX, tapY));
    }
    if (mappedInput.wasScreenTouchReleased()) {
      applyResult(game_.onRelease());
    }
  }

  MappedInputManager::SwipeDir dir = mappedInput.wasSwipe();
  if (dir != MappedInputManager::SwipeDir::None) {
    int sx = 200, sy = 200, ex = 200, ey = 200;
    if (dir == MappedInputManager::SwipeDir::Left) ex = 100;
    else if (dir == MappedInputManager::SwipeDir::Right) ex = 300;
    else if (dir == MappedInputManager::SwipeDir::Up) ey = 100;
    else if (dir == MappedInputManager::SwipeDir::Down) ey = 300;
    applyResult(game_.onSwipe(sx, sy, ex, ey));
    return;
  }

  if (mappedInput.wasScreenTapped(tapX, tapY)) {
    if (game_.usesHold() && mappedInput.tapWasHeldLong()) {
      applyResult(game_.onHold(tapX, tapY));
    } else {
      applyResult(game_.onTap(tapX, tapY));
    }
    return;
  }

  if (game_.update()) {
    dirty_ = true;
    requestUpdate();
  }
}

void PocketPlayActivity::render(RenderLock&& lock) {
  (void)lock;
  if (!dirty_) return;
  dirty_ = false;

  uint8_t* frame = renderer.getFrameBuffer();
  if (!frame) return;

  updateHeaderBackTarget();

  static freeink::ui::HeaderProps statusProps;
  statusProps.status.battery.label = nullptr;
  GUI.applyHeaderStatus(renderer, statusProps);
  ui::HeaderStatus status;
  status.percent = statusProps.status.battery.percent;
  status.charging = statusProps.status.battery.charging;
  status.showPercent = statusProps.status.battery.label != nullptr;
  status.wifi = statusProps.status.showWifi;
  status.bluetooth = statusProps.status.showBluetooth;
  status.showClock = SETTINGS.clockShowInHeader != 0;
  status.use12HourClock = SETTINGS.clockFormat == 1;
  ui::setHeaderStatus(status);

  // Clear frame to white
  memset(frame, 0xFF, renderer.getBufferSize());

  game_.draw(frame);

  if (fullRefresh_) {
    fullRefresh_ = false;
    fastRefreshCount_ = 0;
    renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  } else if (++fastRefreshCount_ >= kPeriodicHalfRefreshInterval) {
    fastRefreshCount_ = 0;
    renderer.displayBuffer(HalDisplay::HALF_REFRESH);
  } else {
    renderer.displayBuffer(HalDisplay::FAST_REFRESH);
  }
}

}  // namespace pocketplay
