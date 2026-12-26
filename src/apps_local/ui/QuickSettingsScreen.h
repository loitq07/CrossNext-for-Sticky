#include "StatusBattery.h"
#pragma once

#include <FreeInkUIIcon.h>
#include <I18n.h>
#include <components/bars/battery-indicator.h>

#include <algorithm>
#include <cstdio>

#include "../../components/icons/listIcons.h"
#include "BluetoothState.h"
#include "ExtraIcons.h"
#include "FitText.h"
#include "HomeIcons.h"
#include "PixelMenu.h"
#include "ProfileCardGrid.h"
#include "QuickAction.h"
#include "SettingsOptionIcons.h"
#include "UnifiedDesignTokens.h"

namespace quickui {
namespace fui = freeink::ui;
inline fui::Rect intersect(fui::Rect a, fui::Rect b) {
  const int left = std::max<int>(a.x, b.x), top = std::max<int>(a.y, b.y);
  return fui::makeRect(left, top, std::max(0, std::min<int>(a.right(), b.right()) - left),
                       std::max(0, std::min<int>(a.bottom(), b.bottom()) - top));
}
inline void styleConfiguration(fui::ListProps& props, bool checkboxRows = true) {
  props.rowStyles.selected = props.rowStyles.normal;
  props.rowStyles.focused = props.rowStyles.normal;
  props.rowStyles.active = props.rowStyles.normal;
  props.selectionMarker = checkboxRows ? fui::SelectionMarker::None : fui::SelectionMarker::Underline;
  props.markerThickness = 2;
  props.toggleHeight = props.toggleWidth;
  props.toggleCheckbox = true;
  props.checkboxCheckmark = true;
}
inline const char* label(Shortcut shortcut, bool lightOn = true, bool warmOn = true, bool plugins = false) {
  switch (shortcut) {
    case Shortcut::Dark:
      return tr(STR_NIGHT_MODE);
    case Shortcut::Refresh:
      return tr(STR_QUICK_REFRESH);
    case Shortcut::Rotate:
      return tr(STR_QUICK_ROTATE);
    case Shortcut::Light:
      return lightOn ? tr(STR_QUICK_LIGHT_OFF) : tr(STR_QUICK_LIGHT_ON);
    case Shortcut::Warm:
      return warmOn ? tr(STR_QUICK_WARM_OFF) : tr(STR_QUICK_WARM_ON);
    case Shortcut::Wifi:
      return tr(STR_QUICK_WIFI);
    case Shortcut::Bluetooth:
      return tr(STR_BT_SHORT_NAME);
    case Shortcut::Lock:
      return tr(STR_QUICK_LOCK);
    case Shortcut::Sleep:
      return tr(STR_POWER_SLEEP);
    case Shortcut::Off:
      return tr(STR_POWER_OFF);
    case Shortcut::Restart:
      return tr(STR_POWER_RESTART);
    case Shortcut::KeySound:
      return tr(STR_KEY_SOUND);
    case Shortcut::Tilt:
      return tr(STR_TILT_PAGE_TURN);
    case Shortcut::Screenshot:
      return tr(STR_QUICK_SCREENSHOT);
    case Shortcut::Files:
      return tr(STR_BROWSE_FILES);
    case Shortcut::Library:
      return tr(STR_MENU_RECENT_BOOKS);
    case Shortcut::ReadLater:
      return tr(STR_READ_LATER);
    case Shortcut::Transfer:
      return tr(STR_FILE_TRANSFER);
    case Shortcut::Stats:
      return tr(STR_READING_STATS_TITLE);
    case Shortcut::Games:
      return tr(STR_HOME_GAMES);
    case Shortcut::Apps:
      return tr(STR_HOME_APPS);
    case Shortcut::Services:
      return plugins ? tr(STR_PLUGINS) : tr(STR_OPDS_BROWSER);
    case Shortcut::Settings:
      return tr(STR_SETTINGS_TITLE);
    case Shortcut::UsbDrive:
      return tr(STR_USB_DRIVE);
    case Shortcut::AppStore:
      return tr(STR_APPSTORE_TITLE);
    case Shortcut::AppShortcut0:
    case Shortcut::AppShortcut1:
    case Shortcut::AppShortcut2:
    case Shortcut::AppShortcut3:
    case Shortcut::Count:
      break;
  }
  return "";
}
inline const freeink::Icon& icon(Shortcut shortcut, bool on = true, bool right = false, bool plugins = false) {
  static constexpr freeink::Icon contrast{64, 64, 32, settingsicons::ContrastBits};
  static constexpr freeink::Icon moon{64, 64, 32, settingsicons::QuickMoonBits};
  static constexpr freeink::Icon refresh{64, 64, 32, settingsicons::QuickRefreshBits};
  static constexpr freeink::Icon rotate{64, 64, 32, settingsicons::QuickRotateBits};
  static constexpr freeink::Icon rotateRight{64, 64, 32, settingsicons::QuickRotateRightBits};
  static constexpr freeink::Icon light{64, 64, 32, settingsicons::QuickLightBits};
  static constexpr freeink::Icon lightOff{64, 64, 32, settingsicons::QuickLightOffBits};
  static constexpr freeink::Icon warm{64, 64, 32, settingsicons::QuickWarmBits};
  static constexpr freeink::Icon warmOff{64, 64, 32, settingsicons::QuickWarmOffBits};
  static constexpr freeink::Icon wifi{64, 64, 32, settingsicons::QuickWifiBits};
  static constexpr freeink::Icon bluetooth{64, 64, 32, settingsicons::QuickBluetoothBits};
  static constexpr freeink::Icon noTouch{64, 64, 32, settingsicons::TouchBits};
  static constexpr freeink::Icon power{64, 64, 32, settingsicons::QuickPowerBits};
  static constexpr freeink::Icon keySound{64, 64, 32, settingsicons::QuickKeySoundBits};
  static constexpr freeink::Icon keySoundOff{64, 64, 32, settingsicons::QuickKeySoundOffBits};
  static constexpr freeink::Icon tilt{64, 64, 32, settingsicons::QuickTiltBits};
  static constexpr freeink::Icon screenshot{64, 64, 32, settingsicons::QuickScreenshotBits};
  static constexpr freeink::Icon services{64, 64, 32, settingsrowart::GlobeBits};
  switch (shortcut) {
    case Shortcut::Dark:
      return contrast;
    case Shortcut::Sleep:
      return moon;
    case Shortcut::Refresh:
    case Shortcut::Restart:
      return refresh;
    case Shortcut::Rotate:
      return right ? rotateRight : rotate;
    case Shortcut::Light:
      return on ? light : lightOff;
    case Shortcut::Warm:
      return on ? warm : warmOff;
    case Shortcut::Wifi:
      return wifi;
    case Shortcut::Bluetooth:
      return bluetooth;
    case Shortcut::Lock:
      return noTouch;
    case Shortcut::Off:
      return power;
    case Shortcut::KeySound:
      return on ? keySound : keySoundOff;
    case Shortcut::Tilt:
      return tilt;
    case Shortcut::Screenshot:
      return screenshot;
    case Shortcut::Files:
      return homeicons::Folder64;
    case Shortcut::Library:
      return homeicons::Library64;
    case Shortcut::ReadLater:
      return extra_notes_64;
    case Shortcut::Transfer:
      return homeicons::Send64;
    case Shortcut::Stats:
      return homeicons::Stats64;
    case Shortcut::Games:
      return homeicons::Games64;
    case Shortcut::Apps:
      return homeicons::Apps64;
    case Shortcut::Services:
      return plugins ? icon_blocks_32 : services;
    case Shortcut::Settings:
      return homeicons::Settings64;
    case Shortcut::UsbDrive:
      return icon_usb_32;
    case Shortcut::AppStore:
      return icon_download_32;
    case Shortcut::AppShortcut0:
    case Shortcut::AppShortcut1:
    case Shortcut::AppShortcut2:
    case Shortcut::AppShortcut3:
      return homeicons::Apps64;
    case Shortcut::Count:
      break;
  }
  return light;
}
inline const freeink::Icon& pickQuickIcon(int size, const freeink::Icon& i24, const freeink::Icon& i32,
                                          const freeink::Icon& i40, const freeink::Icon& i48) {
  return size <= 24 ? i24 : (size <= 32 ? i32 : (size <= 40 ? i40 : i48));
}
inline const freeink::Icon& iconForSize(Shortcut shortcut, int size, bool on = true, bool right = false,
                                        bool plugins = false) {
  switch (shortcut) {
    case Shortcut::Dark:
      return pickQuickIcon(size, settingsicons::ContrastIcon24, settingsicons::ContrastIcon32,
                           settingsicons::ContrastIcon40, settingsicons::ContrastIcon48);
    case Shortcut::Sleep:
      return pickQuickIcon(size, settingsicons::QuickMoonIcon24, settingsicons::QuickMoonIcon32,
                           settingsicons::QuickMoonIcon40, settingsicons::QuickMoonIcon48);
    case Shortcut::Refresh:
    case Shortcut::Restart:
      return pickQuickIcon(size, settingsicons::QuickRefreshIcon24, settingsicons::QuickRefreshIcon32,
                           settingsicons::QuickRefreshIcon40, settingsicons::QuickRefreshIcon48);
    case Shortcut::Rotate:
      return right ? pickQuickIcon(size, settingsicons::QuickRotateRightIcon24, settingsicons::QuickRotateRightIcon32,
                                   settingsicons::QuickRotateRightIcon40, settingsicons::QuickRotateRightIcon48)
                   : pickQuickIcon(size, settingsicons::QuickRotateIcon24, settingsicons::QuickRotateIcon32,
                                   settingsicons::QuickRotateIcon40, settingsicons::QuickRotateIcon48);
    case Shortcut::Light:
      return on ? pickQuickIcon(size, settingsicons::QuickLightIcon24, settingsicons::QuickLightIcon32,
                                settingsicons::QuickLightIcon40, settingsicons::QuickLightIcon48)
                : pickQuickIcon(size, settingsicons::QuickLightOffIcon24, settingsicons::QuickLightOffIcon32,
                                settingsicons::QuickLightOffIcon40, settingsicons::QuickLightOffIcon48);
    case Shortcut::Warm:
      return on ? pickQuickIcon(size, settingsicons::QuickWarmIcon24, settingsicons::QuickWarmIcon32,
                                settingsicons::QuickWarmIcon40, settingsicons::QuickWarmIcon48)
                : pickQuickIcon(size, settingsicons::QuickWarmOffIcon24, settingsicons::QuickWarmOffIcon32,
                                settingsicons::QuickWarmOffIcon40, settingsicons::QuickWarmOffIcon48);
    case Shortcut::Wifi:
      return pickQuickIcon(size, settingsicons::QuickWifiIcon24, settingsicons::QuickWifiIcon32,
                           settingsicons::QuickWifiIcon40, settingsicons::QuickWifiIcon48);
    case Shortcut::Bluetooth:
      return pickQuickIcon(size, settingsicons::QuickBluetoothIcon24, settingsicons::QuickBluetoothIcon32,
                           settingsicons::QuickBluetoothIcon40, settingsicons::QuickBluetoothIcon48);
    case Shortcut::Lock:
      return pickQuickIcon(size, settingsicons::TouchIcon24, settingsicons::TouchIcon32, settingsicons::TouchIcon40,
                           settingsicons::TouchIcon48);
    case Shortcut::Off:
      return pickQuickIcon(size, settingsicons::QuickPowerIcon24, settingsicons::QuickPowerIcon32,
                           settingsicons::QuickPowerIcon40, settingsicons::QuickPowerIcon48);
    case Shortcut::KeySound:
      return on ? pickQuickIcon(size, settingsicons::QuickKeySoundIcon24, settingsicons::QuickKeySoundIcon32,
                                settingsicons::QuickKeySoundIcon40, settingsicons::QuickKeySoundIcon48)
                : pickQuickIcon(size, settingsicons::QuickKeySoundOffIcon24, settingsicons::QuickKeySoundOffIcon32,
                                settingsicons::QuickKeySoundOffIcon40, settingsicons::QuickKeySoundOffIcon48);
    case Shortcut::Tilt:
      return pickQuickIcon(size, settingsicons::QuickTiltIcon24, settingsicons::QuickTiltIcon32,
                           settingsicons::QuickTiltIcon40, settingsicons::QuickTiltIcon48);
    case Shortcut::Screenshot:
      return pickQuickIcon(size, settingsicons::QuickScreenshotIcon24, settingsicons::QuickScreenshotIcon32,
                           settingsicons::QuickScreenshotIcon40, settingsicons::QuickScreenshotIcon48);
    case Shortcut::Files:
      return homeicons::Folder(size);
    case Shortcut::Library:
      return homeicons::Library(size);
    case Shortcut::ReadLater:
      return size <= 48 ? extra_notes_32 : extra_notes_64;
    case Shortcut::Transfer:
      return homeicons::Send(size);
    case Shortcut::Stats:
      return homeicons::Stats(size);
    case Shortcut::Games:
      return homeicons::Games(size);
    case Shortcut::Apps:
      return homeicons::Apps(size);
    case Shortcut::Services:
      if (plugins) return homeicons::Plugins(size);
      return pickQuickIcon(size, settingsrowart::GlobeIcon24, settingsrowart::GlobeIcon32,
                           settingsrowart::GlobeIcon40, settingsrowart::GlobeIcon48);
    case Shortcut::Settings:
      return homeicons::Settings(size);
    case Shortcut::UsbDrive:
      return size <= 24 ? icon_usb_24 : icon_usb_32;
    case Shortcut::AppStore:
      return size <= 24 ? icon_download_24 : icon_download_32;
    case Shortcut::AppShortcut0:
    case Shortcut::AppShortcut1:
    case Shortcut::AppShortcut2:
    case Shortcut::AppShortcut3:
      return homeicons::Apps(size);
    case Shortcut::Count:
      break;
  }
  return pickQuickIcon(size, settingsicons::QuickLightIcon24, settingsicons::QuickLightIcon32,
                       settingsicons::QuickLightIcon40, settingsicons::QuickLightIcon48);
}
enum : fui::ActionId {
  Brightness = 1,
  Warmth,
  ToggleLight,
  BrightnessStep,
  WarmthStep,
  Tile,
  ToggleWarmth,
  BluetoothSettings,
  WifiSettings,
  Customize,
  ProfileToggle,
  ProfilePick,
  ProfileManage
};
struct Model {
  struct CustomTile {
    const char* label = nullptr;
    const freeink::Icon* icon = nullptr;
  };
  struct ProfileItem {
    char name[28]{};
    bool active = false;
    bool locked = false;
  };
  char time[9] = "--:--";
  int brightness = 60, warmth = 50, battery = 100;
  uint8_t shortcuts[4] = {0, 1, 2, 3};
  bluetoothui::State bluetooth = bluetoothui::State::Off;
  bool wifiConnected = false, charging = false, shadeBackdrop = true;
  bool rotateRight = false;
  bool light = true, temperature = true, night = false, touch = true, touchOn = true, lightOn = true;
  uint8_t row1Count = 4;
  uint8_t extraShortcuts[8] = {0};
  uint8_t extraCount = 0;
  CustomTile appShortcuts[kAppShortcutCount]{};
  bool keySoundOn = false, tiltOn = false, wifiActive = false, plugins = false;
  // "24.5°C · 62%" from the on-board climate sensor; empty = no sensor/reading.
  char climate[24] = "";
  char profileName[28] = "";
  bool profileLocked = false;
  uint8_t profileCount = 1;
  bool profilePickerOpen = false;
  ProfileItem profiles[8]{};
  int tileRows() const { return !touch ? 0 : (1 + (extraCount + 3) / 4); }
};
struct Work {
  fui::ButtonProps button;
  fui::SliderProps slider;
  char label[96]{};
};
struct Layout {
  fui::Rect header, profile, tiles, brightness, warmth;
  int tileRowHeight = 0, tileRowGap = 0;
  int bottom = 0;
};
inline bool hasBluetoothStatus(bluetoothui::State state) {
  return state != bluetoothui::State::Off && state != bluetoothui::State::Unavailable;
}
inline int headerBarHeight(const fui::DeviceContext& device, bool bluetooth);
struct BluetoothSpacing {
  int banner, gap, tilesGap, sectionGap, rowGap, footer;
};
inline constexpr BluetoothSpacing kBluetoothSpacing{56, 8, 16, 24, 24, 54};
inline int headerBarHeight(const fui::DeviceContext& device, bool bluetooth) {
  return chrome::lightHeader || (bluetooth && device.width > device.height) ? 44 : (bluetooth ? 56 : 66);
}
inline Layout layoutForRows(const fui::DeviceContext& device, bool light, bool temperature, bool touch,
                            bool bluetooth = false, int tileRows = 1) {
  if (tileRows < 1) tileRows = 1;
  if (tileRows > 3) tileRows = 3;
  const auto safe = device.safeRect();
  const bool wide = device.width > device.height;
  const int x = safe.x + 18, width = safe.width - 36;
  Layout out;
  const int headerHeight =
      headerBarHeight(device, bluetooth) + (bluetooth ? kBluetoothSpacing.gap + kBluetoothSpacing.banner : 0);
  out.header = fui::makeRect(x, safe.y + 4, width, headerHeight);
  const int profileH = (wide && light && tileRows >= 3) ? 44 : (chrome::lightHeader || wide ? 72 : 76);
  const int profileGap = (wide && tileRows >= 3) ? 4 : (bluetooth ? 8 : 6);
  out.profile = fui::makeRect(x, out.header.bottom() + profileGap, width, profileH);
  if (chrome::lightHeader) {
    int y = out.profile.bottom() + (bluetooth ? 10 : 6);
    if (light) {
      const int sliderH = (wide && tileRows >= 3) ? 68 : (tileRows >= 3 ? 80 : 92);
      const int rowWidth = wide && temperature ? (width - 24) / 2 : width;
      out.brightness = fui::makeRect(x, y, rowWidth, sliderH);
      if (temperature)
        out.warmth = wide ? fui::makeRect(x + rowWidth + 24, y, rowWidth, sliderH)
                          : fui::makeRect(x, y + sliderH + (bluetooth ? 14 : 10), rowWidth, sliderH);
      y = temperature ? out.warmth.bottom() : out.brightness.bottom();
    }
    const int rowH = tileRows >= 3 ? (wide ? (light ? 60 : 70) : 80) : (bluetooth ? 96 : 92);
    const int gap = tileRows >= 3 ? 4 : 8;
    out.tileRowHeight = touch ? rowH : 0;
    out.tileRowGap = touch && tileRows > 1 ? gap : 0;
    out.tiles =
        fui::makeRect(x, y + (bluetooth ? (tileRows >= 3 && wide ? 6 : 12) : 10), width,
                      touch ? (rowH * tileRows + gap * (tileRows - 1)) : 0);
    out.bottom = std::min<int>(safe.bottom(), out.tiles.bottom() + (bluetooth ? kBluetoothSpacing.footer : 46));
    return out;
  }
  int rowH = 0;
  int gap = wide ? 8 : 10;
  const bool compactStack = !wide && light && temperature && tileRows >= 3 && safe.height < 760;
  if (tileRows == 1) {
    rowH = wide ? (bluetooth ? 110 : 120) : 140;
  } else if (tileRows == 2) {
    rowH = wide ? (bluetooth ? 100 : 110) : 128;
  } else {
    gap = wide ? 4 : (compactStack ? 4 : (light ? 6 : 8));
    rowH = wide ? (light ? 48 : 72) : (compactStack ? 74 : (light ? 84 : 120));
  }
  out.tileRowHeight = touch ? rowH : 0;
  out.tileRowGap = touch && tileRows > 1 ? gap : 0;
  out.tiles = fui::makeRect(x, out.profile.bottom() + (bluetooth ? (wide ? 6 : (compactStack ? 8 : 12)) : 10), width,
                            touch ? (rowH * tileRows + gap * (tileRows - 1)) : 0);
  int y = out.tiles.bottom() + (touch ? (compactStack ? 10 : (bluetooth ? (wide ? 10 : 16) : 20)) : 8);
  if (light) {
    const int rowW = wide && temperature ? (width - 24) / 2 : width;
    const int sliderH = (wide && tileRows >= 3) ? 94 : (compactStack ? 96 : (tileRows >= 3 ? 108 : 120));
    out.brightness = fui::makeRect(x, y, rowW, sliderH);
    if (temperature)
      out.warmth = wide ? fui::makeRect(x + rowW + 24, y, rowW, sliderH)
                        : fui::makeRect(x, y + sliderH + (compactStack ? 10 : (bluetooth ? 20 : 16)), rowW, sliderH);
    y = temperature ? out.warmth.bottom() : out.brightness.bottom();
  }
  out.bottom = std::min<int>(safe.bottom(), y + (bluetooth ? kBluetoothSpacing.footer : 54));
  return out;
}
inline Layout layout(const fui::DeviceContext& device, bool light, bool temperature, bool touch,
                     bool bluetooth = false, bool extraRow = false) {
  return layoutForRows(device, light, temperature, touch, bluetooth, extraRow ? 2 : 1);
}
inline Layout layoutForModel(const fui::DeviceContext& device, const Model& model) {
  const bool bluetooth = hasBluetoothStatus(model.bluetooth);
  if (!model.profilePickerOpen) {
    return layoutForRows(device, model.light, model.temperature, model.touch, bluetooth, std::max(1, model.tileRows()));
  }
  const auto safe = device.safeRect();
  const bool wide = device.width > device.height;
  const int x = safe.x + 18, width = safe.width - 36;
  Layout out;
  const int headerHeight =
      headerBarHeight(device, bluetooth) + (bluetooth ? kBluetoothSpacing.gap + kBluetoothSpacing.banner : 0);
  out.header = fui::makeRect(x, safe.y + 4, width, headerHeight);
  const int count = std::max<int>(1, model.profileCount);
  const int secHeaderH = 34;
  const int gridTop = out.header.bottom() + 10 + secHeaderH + 8;
  const int maxGridH = std::max(110, int(safe.bottom()) - gridTop - (chrome::lightHeader ? 52 : 58));
  const auto grid = profileui::computeGrid(count, width, maxGridH, wide);
  const int gridH = grid.rows * grid.cardH + (grid.rows - 1) * grid.rowGap;
  out.profile = fui::makeRect(x, out.header.bottom() + 10, width, secHeaderH + 8 + gridH);
  out.bottom = std::min<int>(safe.bottom(), out.profile.bottom() + (chrome::lightHeader ? 54 : 60));
  return out;
}
// The footer band along the sheet's bottom edge: close chevron in the middle,
// Customize at the right, the climate reading in the bottom-left corner.
inline int footerY(const Layout& g) { return g.bottom - (chrome::lightHeader ? 44 : 50); }
inline int footerHeight() { return chrome::lightHeader ? 44 : 46; }
// Left of the close button (centred, 96 wide), so the reading never covers it.
inline fui::Rect climateRect(const Layout& g, int screenWidth) {
  const int right = screenWidth / 2 - 48 - 8;
  return fui::makeRect(g.header.x, footerY(g), std::max(0, right - int(g.header.x)), footerHeight());
}
template <typename Screen>
void button(Screen& screen, Work& work, fui::Rect rect, const char* label, fui::ActionId action, int value = 0) {
  work.button = {};
  auto& p = work.button;
  p.styles = chrome::lightHeader ? lightui::controlStyles(true) : pixelui::buttonStyles();
  p.action = action;
  p.value = value;
  p.label = label;
  p.text.font = chrome::lightHeader ? pixelui::kBody : pixelui::kSmall;
  p.text.align = fui::TextAlign::Center;
  p.minTouchSize = 0;
  screen.button(p, rect);
}
template <typename Screen>
void slider(Screen& screen, const Model& model, Work& work, fui::Rect box, bool warmth) {
  const int value = warmth ? model.warmth : model.brightness;
  if (chrome::lightHeader) {
    std::snprintf(work.label, sizeof(work.label), "%s: %d%%", warmth ? tr(STR_WARMTH) : tr(STR_BRIGHTNESS), value);
    pixelui::text(screen.target(), fui::makeRect(box.x, box.y, box.width, 36), work.label, 0);
    const int y = box.y + 38, step = 52;
    button(screen, work, fui::makeRect(box.x, y, step, step), "-", warmth ? WarmthStep : BrightnessStep, -10);
    button(screen, work, fui::makeRect(box.right() - step, y, step, step), "+", warmth ? WarmthStep : BrightnessStep,
           10);
    const auto action = warmth ? Warmth : Brightness;
    const auto band = fui::makeRect(box.x + 62, y, box.width - 124, 52);
    const auto track = fui::makeRect(band.x, y + 12, band.width, 28);
    screen.target().fill(track, lightui::paper, 4);
    const int filled = (track.width - 2) * value / 100;
    if (filled) {
      const auto previousClip = screen.target().clipRect();
      screen.target().setClipRect(
          intersect(previousClip, fui::makeRect(track.x + 1, track.y + 1, filled, track.height - 2)));
      screen.target().fill(track.inset({1, 1, 1, 1}), lightui::ink, 3);
      screen.target().setClipRect(previousClip);
    }
    screen.target().stroke(track, lightui::ink, 1, 4);
    for (int n = 1; n < 10; ++n)
      screen.target().fill(fui::makeRect(track.x + track.width * n / 10, track.y + 7, 1, 14),
                           n * 10 <= value ? lightui::paper : lightui::ink);
    screen.frame().hit(band, action, value, fui::InputTouch | fui::InputDrag);
    return;
  }
  const auto& controlIcon =
      iconForSize(warmth ? Shortcut::Warm : Shortcut::Light, 40, warmth ? model.warmth > 0 : model.lightOn);
  screen.target().bitmap(fui::makeRect(box.x, box.y, 44, 44), fui::bitmapFromIcon(controlIcon),
                         fui::BitmapMode::Center);
  pixelui::copyCaps(work.label, sizeof(work.label), warmth ? tr(STR_WARMTH) : tr(STR_BRIGHTNESS));
  pixelui::text(screen.target(), fui::makeRect(box.x + 44, box.y, box.width - 118, 40), work.label, pixelui::kSmall);
  std::snprintf(work.label, sizeof(work.label), "%d%%", value);
  pixelui::text(screen.target(), fui::makeRect(box.right() - 74, box.y, 74, 40), work.label, pixelui::kSmall,
                fui::Color::Black, fui::TextAlign::Right);
  const int y = box.y + 54, step = 54;
  const auto action = warmth ? WarmthStep : BrightnessStep;
  button(screen, work, fui::makeRect(box.x, y, step, step), "-", action, -10);
  button(screen, work, fui::makeRect(box.right() - step, y, step, step), "+", action, 10);
  work.slider = {};
  auto& p = work.slider;
  p.value = value;
  p.action = warmth ? Warmth : Brightness;
  p.inputMask = fui::InputTouch | fui::InputDrag;
  p.track = fui::Paint::solid(fui::Color::White);
  p.fill = fui::Paint::solid(fui::Color::Black);
  p.knob = fui::Paint::solid(fui::Color::White);
  p.knobWidth = 22;
  p.knobHeight = 44;
  p.trackHeight = 10;
  p.horizontalPadding = 0;
  p.minTouchSize = 0;
  const auto track = fui::makeRect(box.x + step + 12, y, box.width - 2 * step - 24, step);
  fui::slider(screen.frame(), track, p);
  screen.target().stroke(fui::makeRect(track.x, y + (step - 10) / 2, track.width, 10),
                         fui::Paint::solid(fui::Color::Black), 2);
  const int knobX = track.x + (track.width - p.knobWidth) * value / 100;
  const auto knob = fui::makeRect(knobX, y + (step - p.knobHeight) / 2, p.knobWidth, p.knobHeight);
  screen.target().fill(knob, fui::Paint::solid(fui::Color::White));
  screen.target().stroke(knob, fui::Paint::solid(fui::Color::Black), 3);
  {
    work.button = {};
    work.button.styles.explicitlySet = true;
    work.button.action = Tile;
    work.button.value = static_cast<int16_t>(warmth ? Shortcut::Warm : Shortcut::Light);
    work.button.minTouchSize = 0;
    screen.button(work.button, fui::makeRect(box.x, box.y, 44, 44));
  }
}
inline bool isShortcutChecked(Shortcut shortcut, const Model& model) {
  switch (shortcut) {
    case Shortcut::Dark:
      return model.night;
    case Shortcut::Wifi:
      return model.wifiActive || model.wifiConnected;
    case Shortcut::Bluetooth:
      return hasBluetoothStatus(model.bluetooth);
    case Shortcut::Light:
      return model.lightOn;
    case Shortcut::Warm:
      return model.warmth > 0;
    case Shortcut::KeySound:
      return model.keySoundOn;
    case Shortcut::Tilt:
      return model.tiltOn;
    case Shortcut::Lock:
      return !model.touchOn;
    default:
      return false;
  }
}
inline bool isShortcutIconOn(Shortcut shortcut, const Model& model) {
  if (shortcut == Shortcut::Warm) return model.warmth > 0;
  if (shortcut == Shortcut::KeySound) return model.keySoundOn;
  return model.lightOn;
}
template <typename Screen>
void drawTileRow(Screen& screen, const Model& model, Work& work, fui::Rect tilesRect, int rowY, int rowHeight,
                 const uint8_t* shortcuts, int count) {
  const int width = tilesRect.width / 4;
  const int startX = tilesRect.x + (count < 4 ? (tilesRect.width - width * count) / 2 : 0);
  const int size =
      chrome::lightHeader ? (rowHeight < 92 ? 38 : 44)
                          : std::min(96, std::max(36, rowHeight - (rowHeight < 105 ? 46 : 54)));
  const int iconSize = chrome::lightHeader ? (size < 44 ? 24 : 32) : (size < 54 ? 32 : size < 68 ? 40 : 48);
  const int captionGap = rowHeight < 105 ? 4 : 6;
  const int captionH = rowHeight < 105 ? 40 : 46;
  for (int n = 0; n < count; ++n) {
    const auto shortcut = static_cast<Shortcut>(shortcuts[n]);
    const auto box = fui::makeRect(startX + width * n + (width - size) / 2, rowY, size, size);
    const int appIdx = static_cast<int>(shortcut) - static_cast<int>(Shortcut::AppShortcut0);
    const auto* custom = (appIdx >= 0 && appIdx < kAppShortcutCount) ? &model.appShortcuts[appIdx] : nullptr;
    work.button = {};
    work.button.styles = pixelui::buttonStyles();
    const auto& tileIcon =
        (custom && custom->icon)
            ? *custom->icon
            : iconForSize(shortcut, iconSize, isShortcutIconOn(shortcut, model), model.rotateRight, model.plugins);
    work.button.icon = fui::bitmapFromIcon(tileIcon);
    work.button.iconSize = (custom && custom->icon && work.button.icon.width > size - 4) ? iconSize : 0;
    if (chrome::lightHeader) {
      work.button.styles = lightui::controlStyles(true);
      if (shortcut == Shortcut::Light || shortcut == Shortcut::Warm) {
        auto& styles = work.button.styles;
        styles.selected.background = styles.focused.background = styles.active.background = lightui::paper;
        styles.selected.borderWidth = styles.focused.borderWidth = styles.active.borderWidth = 0;
      }
    }
    work.button.state = isShortcutChecked(shortcut, model) ? fui::StateChecked : fui::StateNormal;
    work.button.inputMask = fui::InputTouch | fui::InputLongPress;
    work.button.action = Tile;
    work.button.value = shortcuts[n];
    work.button.minTouchSize = 0;
    screen.button(work.button, box);
    const char* rawLabel =
        (custom && custom->label) ? custom->label : label(shortcut, model.lightOn, model.warmth > 0, model.plugins);
    if (chrome::lightHeader)
      pixelui::copyNatural(work.label, sizeof(work.label), rawLabel);
    else
      pixelui::copyCaps(work.label, sizeof(work.label), rawLabel);
    fui::TextStyle caption;
    caption.font = chrome::lightHeader ? fui::HEADER_CLOCK_FONT : 3;
    caption.align = fui::TextAlign::Center;
    caption.maxLines = 2;
    const auto captionRect = fui::makeRect(startX + n * width, box.bottom() + captionGap, width, captionH);
    const auto previousClip = screen.target().clipRect();
    const bool clipped = screen.target().setClipRect(intersect(previousClip, captionRect));
    screen.target().text(captionRect, work.label, caption);
    if (clipped) screen.target().setClipRect(previousClip);
  }
}
template <typename Screen>
void drawProfileBar(Screen& screen, const Model& model, Work& work, fui::Rect box) {
  if (box.empty()) return;
  const uint8_t r = lightui::radius();
  screen.target().fill(box, lightui::paper, r);
  screen.target().stroke(box, lightui::ink, chrome::lightHeader ? 1 : pixelui::kBorder, r);

  const char* activeName = model.profileName[0] ? model.profileName : tr(STR_DEFAULT_VALUE);
  const int avSize = std::max(28, std::min(42, int(box.height) - 18));
  const auto avatar = fui::makeRect(box.x + 10, box.y + (box.height - avSize) / 2, avSize, avSize);
  profileui::drawAvatar(screen.target(), avatar, activeName, true, model.profileLocked, false, pixelui::kSmall, false);

  const int switchW = std::min<int>(116, std::max<int>(90, box.width / 4));
  const int switchH = std::max(28, std::min(38, int(box.height) - 18));
  const auto switchRect = fui::makeRect(box.right() - switchW - 10, box.y + (box.height - switchH) / 2, switchW, switchH);
  const uint8_t pillR = chrome::lightHeader ? 4 : 0;
  screen.target().fill(switchRect, lightui::paper, pillR);
  screen.target().stroke(switchRect, lightui::ink, 1, pillR);
  fui::TextStyle switchStyle;
  switchStyle.font = fui::HEADER_CLOCK_FONT;
  switchStyle.color = fui::Color::Black;
  switchStyle.bold = true;
  switchStyle.align = fui::TextAlign::Center;
  switchStyle.maxLines = 1;
  fittext::draw(screen.target(), switchRect.inset({2, 6, 2, 6}), tr(STR_PROFILE_SWITCH_SHORT), switchStyle, 1);

  char statusBuf[64]{};
  if (model.profileCount > 1 && model.profileLocked) {
    char countBuf[32]{};
    std::snprintf(countBuf, sizeof(countBuf), tr(STR_PROFILE_COUNT_FORMAT), static_cast<int>(model.profileCount));
    std::snprintf(statusBuf, sizeof(statusBuf), "%s \xC2\xB7 %s", tr(STR_PROFILE_LOCKED), countBuf);
  } else if (model.profileCount > 1) {
    std::snprintf(statusBuf, sizeof(statusBuf), tr(STR_PROFILE_COUNT_FORMAT), static_cast<int>(model.profileCount));
  } else if (model.profileLocked) {
    std::snprintf(statusBuf, sizeof(statusBuf), "%s", tr(STR_PROFILE_LOCKED));
  } else {
    std::snprintf(statusBuf, sizeof(statusBuf), "%s", tr(STR_PROFILE_NO_PIN));
  }

  const int textX = avatar.right() + 12;
  const int textW = std::max(0, int(switchRect.x) - textX - 10);
  const auto previousClip = screen.target().clipRect();
  if (box.height >= 58) {
    constexpr int kTopPad = 4;
    constexpr int kLineGap = 4;
    const int innerH = int(box.height) - kTopPad * 2;
    const int nameH = (innerH - kLineGap) / 2;
    const int statusH = std::max(18, innerH - nameH - kLineGap);
    const auto nameRect = fui::makeRect(textX, box.y + kTopPad, textW, nameH);
    const auto statusRect = fui::makeRect(textX, nameRect.bottom() + kLineGap, textW, statusH);

    fui::TextStyle nameStyle;
    nameStyle.font = pixelui::kSmall;
    nameStyle.color = fui::Color::Black;
    nameStyle.bold = true;
    nameStyle.align = fui::TextAlign::Left;
    nameStyle.maxLines = 1;
    if (screen.target().setClipRect(intersect(previousClip, nameRect))) {
      fittext::draw(screen.target(), nameRect, activeName, nameStyle, 1);
      screen.target().setClipRect(previousClip);
    }

    fui::TextStyle statusStyle;
    statusStyle.font = 3;
    statusStyle.color = fui::Color::Black;
    statusStyle.align = fui::TextAlign::Left;
    statusStyle.maxLines = 1;
    if (screen.target().setClipRect(intersect(previousClip, statusRect))) {
      fittext::draw(screen.target(), statusRect, statusBuf, statusStyle, 1);
      screen.target().setClipRect(previousClip);
    }
  } else {
    std::snprintf(work.label, sizeof(work.label), "%s \xC2\xB7 %s", activeName, statusBuf);
    fui::TextStyle lineStyle;
    lineStyle.font = fui::HEADER_CLOCK_FONT;
    lineStyle.color = fui::Color::Black;
    lineStyle.bold = true;
    lineStyle.align = fui::TextAlign::Left;
    lineStyle.maxLines = 1;
    const auto lineRect = fui::makeRect(textX, box.y + 4, textW, box.height - 8);
    if (screen.target().setClipRect(intersect(previousClip, lineRect))) {
      fittext::draw(screen.target(), lineRect, work.label, lineStyle, 1);
      screen.target().setClipRect(previousClip);
    }
  }

  if (screen.device().hasTouch) {
    screen.frame().hit(box, ProfileToggle, 0, fui::InputTouch);
  }
}
template <typename Screen>
void build(Screen& screen, const Model& model, Work& work) {
  const bool bluetooth = hasBluetoothStatus(model.bluetooth);
  const auto g = layoutForModel(screen.device(), model);
  const auto bar = fui::makeRect(g.header.x, g.header.y, g.header.width, headerBarHeight(screen.device(), bluetooth));
  fui::SheetProps sheet;
  sheet.radius = 0;
  sheet.ruleWidth = chrome::lightHeader ? 1 : pixelui::kBorder;
  sheet.grabberHeight = sheet.grabberInset = sheet.grabberMargin = 0;
  if (chrome::lightHeader && model.shadeBackdrop)
    lightui::shade(screen.target(),
                   fui::makeRect(0, g.bottom, screen.device().width, screen.device().height - g.bottom));
  screen.sheet(sheet, g.bottom);
  pixelui::copyCaps(work.label, sizeof(work.label), chrome::lightHeader ? "" : tr(STR_SETTINGS_TITLE));
  pixelui::text(screen.target(), fui::makeRect(bar.x, bar.y, bar.width / 3, bar.height), work.label, pixelui::kSmall);
  const auto battery =
      fui::makeRect(g.header.right() - statusbattery::width - statusbattery::terminal,
                    bar.y + (bar.height - statusbattery::height) / 2, statusbattery::width, statusbattery::height);
  const auto wifi = fui::makeRect(battery.x - 126, bar.y, 44, bar.height);
  auto clock = fui::makeRect(chrome::lightHeader ? bar.x : bar.x + bar.width / 3, bar.y, bar.width / 3, bar.height);
  if (model.wifiConnected) clock.width = std::min<int>(clock.width, wifi.x - 8 - clock.x);
  pixelui::text(screen.target(), clock, model.time, pixelui::kSmall, fui::Color::Black,
                chrome::lightHeader ? fui::TextAlign::Left : fui::TextAlign::Center);
  std::snprintf(work.label, sizeof(work.label), "%d%%", model.battery);
  pixelui::text(screen.target(), fui::makeRect(battery.x - 74, bar.y, 66, bar.height), work.label,
                chrome::lightHeader ? 0 : 3, fui::Color::Black, fui::TextAlign::Right);
  statusbattery::draw(screen.target(), battery, model.battery, model.charging, fui::Color::Black);
  if (model.wifiConnected) {
    const int wifiSize = chrome::lightHeader ? 24 : 32;
    const auto glyph =
        fui::makeRect(wifi.x + (wifi.width - wifiSize) / 2, wifi.y + (wifi.height - wifiSize) / 2, wifiSize, wifiSize);
    screen.target().bitmap(glyph, fui::bitmapFromIcon(iconForSize(Shortcut::Wifi, wifiSize)), fui::BitmapMode::Center);
    screen.frame().hit(wifi, WifiSettings, 0, fui::InputTouch);
  }
  if (bluetooth) {
    std::snprintf(work.label, sizeof(work.label), "%s: %s", tr(STR_BT_SHORT_NAME),
                  I18N.get(bluetoothui::bannerLabel(model.bluetooth)));
    const auto banner =
        fui::makeRect(g.header.x, bar.bottom() + kBluetoothSpacing.gap, g.header.width, kBluetoothSpacing.banner);
    screen.frame().hit(banner, BluetoothSettings, 0, fui::InputTouch);
    screen.target().fill(banner, lightui::ink, lightui::radius());
    screen.target().stroke(banner, lightui::ink, chrome::lightHeader ? 1 : pixelui::kBorder, lightui::radius());
    fui::TextStyle status;
    status.font = fui::HEADER_CLOCK_FONT;
    status.color = fui::Color::White;
    status.align = fui::TextAlign::Center;
    fittext::draw(screen.target(), banner.inset({4, 12, 4, 12}), work.label, status, 1);
  }
  if (model.profilePickerOpen) {
    const int secHeaderH = 34;
    const int manageW = std::min<int>(120, g.profile.width / 3);
    const auto titleRect = fui::makeRect(g.profile.x, g.profile.y, g.profile.width - manageW - 10, secHeaderH);
    fui::TextStyle secStyle;
    secStyle.font = pixelui::kBody;
    secStyle.color = fui::Color::Black;
    secStyle.bold = true;
    secStyle.maxLines = 1;
    fittext::draw(screen.target(), titleRect, tr(STR_PROFILE_WHO_READING), secStyle, 1);

    const auto manageRect = fui::makeRect(g.profile.right() - manageW, g.profile.y + 1, manageW, secHeaderH - 2);
    profileui::drawManageButton(screen, manageRect, tr(STR_PROFILE_MANAGE_SHORT), ProfileManage, false);

    const int count = std::min<int>(8, std::max<int>(1, model.profileCount));
    profileui::TileInfo tiles[8]{};
    for (int i = 0; i < count; ++i) {
      const char* name = model.profiles[i].name[0] ? model.profiles[i].name : tr(STR_DEFAULT_VALUE);
      tiles[i] = {name, model.profiles[i].active, model.profiles[i].locked};
    }
    const auto gridArea =
        fui::makeRect(g.profile.x, g.profile.y + secHeaderH + 8, g.profile.width, g.profile.height - secHeaderH - 8);
    profileui::drawProfileGrid(screen, gridArea, tiles, count, -1, ProfilePick,
                               screen.device().width > screen.device().height);

    const int footerY = quickui::footerY(g);
    const int footerH = footerHeight();
    const auto backRect = fui::makeRect(g.header.x, footerY + 4, 110, footerH - 8);
    profileui::drawManageButton(screen, backRect, tr(STR_BACK), ProfileToggle, false);

    work.button = {};
    work.button.styles.explicitlySet = true;
    work.button.action = Tile;
    work.button.value = -1;
    work.button.minTouchSize = 0;
    const int x = screen.device().width / 2, y = g.bottom - (chrome::lightHeader ? 22 : 28);
    screen.button(work.button, fui::makeRect(x - 48, footerY, 96, footerH));
    const auto ink = fui::Paint::solid(fui::Color::Black);
    if (chrome::lightHeader)
      screen.target().fill(fui::makeRect(x - 28, y - 2, 56, 4), ink, 2);
    else {
      screen.target().line({int16_t(x - 20), int16_t(y + 5)}, {int16_t(x), int16_t(y - 5)}, 4, ink);
      screen.target().line({int16_t(x), int16_t(y - 5)}, {int16_t(x + 20), int16_t(y + 5)}, 4, ink);
    }
    return;
  }
  drawProfileBar(screen, model, work, g.profile);
  if (model.touch) {
    const int row1Count = std::min<int>(4, model.row1Count);
    if (row1Count > 0) drawTileRow(screen, model, work, g.tiles, g.tiles.y, g.tileRowHeight, model.shortcuts, row1Count);
    if (model.extraCount > 0) {
      const int row2Y = g.tiles.y + g.tileRowHeight + g.tileRowGap;
      const int row2Count = std::min<int>(4, model.extraCount);
      drawTileRow(screen, model, work, g.tiles, row2Y, g.tileRowHeight, model.extraShortcuts, row2Count);
    }
    if (model.extraCount > 4) {
      const int row3Y = g.tiles.y + 2 * (g.tileRowHeight + g.tileRowGap);
      const int row3Count = std::min<int>(4, int(model.extraCount) - 4);
      drawTileRow(screen, model, work, g.tiles, row3Y, g.tileRowHeight, model.extraShortcuts + 4, row3Count);
    }
    if (!chrome::lightHeader)
      screen.target().fill(fui::makeRect(g.tiles.x, g.tiles.bottom() + 10, g.tiles.width, 3),
                           fui::Paint::solid(fui::Color::Black));
  }
  if (model.light) {
    slider(screen, model, work, g.brightness, false);
    if (model.temperature) slider(screen, model, work, g.warmth, true);
  }
  work.button = {};
  work.button.styles.explicitlySet = true;
  work.button.action = Tile;
  work.button.value = -1;
  work.button.minTouchSize = 0;
  const int x = screen.device().width / 2, y = g.bottom - (chrome::lightHeader ? 22 : 28);
  const int footerY = quickui::footerY(g);
  const int footerH = footerHeight();
  screen.button(work.button, fui::makeRect(x - 48, footerY, 96, footerH));
  if (model.climate[0]) {
    pixelui::text(screen.target(), climateRect(g, screen.device().width), model.climate,
                  chrome::lightHeader ? 0 : pixelui::kSmall);
  }
  const auto ink = fui::Paint::solid(fui::Color::Black);
  if (chrome::lightHeader)
    screen.target().fill(fui::makeRect(x - 28, y - 2, 56, 4), ink, 2);
  else {
    screen.target().line({int16_t(x - 20), int16_t(y + 5)}, {int16_t(x), int16_t(y - 5)}, 4, ink);
    screen.target().line({int16_t(x), int16_t(y - 5)}, {int16_t(x + 20), int16_t(y + 5)}, 4, ink);
  }
  if (screen.device().hasTouch) {
    const auto& customize = chrome::lightHeader ? settingsicons::Sliders32 : settingsicons::Sliders40;
    const auto adjust = fui::makeRect(g.header.right() - 44, footerY, 44, footerH);
    const auto glyph = fui::makeRect(adjust.x + 2, adjust.y + (adjust.height - 40) / 2, 40, 40);
    screen.target().bitmap(glyph, customize, fui::BitmapMode::Center);
    screen.frame().hit(adjust, Customize, 0, fui::InputTouch);
  }
}
}  // namespace quickui
