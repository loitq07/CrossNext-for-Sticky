#pragma once

#include <cstring>

#include "QuickSettingsScreen.h"

namespace quickui {
inline fui::Rect dirtyRegion(const Model& before, const Model& after, const Layout& layout, int width) {
  fui::Rect dirty{};
  const auto add = [&](fui::Rect rect) {
    if (rect.empty()) return;
    if (dirty.empty()) {
      dirty = rect;
      return;
    }
    const int left = std::min<int>(dirty.x, rect.x), top = std::min<int>(dirty.y, rect.y);
    const int right = std::max<int>(dirty.right(), rect.right()), bottom = std::max<int>(dirty.bottom(), rect.bottom());
    dirty = fui::makeRect(left, top, right - left, bottom - top);
  };
  const int beforeRows = 1 + (before.extraCount + 3) / 4;
  const int afterRows = 1 + (after.extraCount + 3) / 4;
  if (before.light != after.light || before.temperature != after.temperature || before.touch != after.touch ||
      before.night != after.night || beforeRows != afterRows ||
      before.profilePickerOpen != after.profilePickerOpen)
    return fui::makeRect(0, 0, width, layout.bottom);
  if (after.profilePickerOpen &&
      (before.profileCount != after.profileCount ||
       std::memcmp(before.profiles, after.profiles, sizeof(before.profiles)) != 0))
    return fui::makeRect(0, 0, width, layout.bottom);
  if (hasBluetoothStatus(before.bluetooth) != hasBluetoothStatus(after.bluetooth))
    return fui::makeRect(0, 0, width, layout.bottom);
  if (std::strcmp(before.time, after.time) || before.battery != after.battery || before.charging != after.charging ||
      before.bluetooth != after.bluetooth || before.wifiConnected != after.wifiConnected)
    add(layout.header);
  if (before.profileLocked != after.profileLocked || before.profileCount != after.profileCount ||
      std::strcmp(before.profileName, after.profileName) != 0)
    add(layout.profile);
  if (before.brightness != after.brightness || before.lightOn != after.lightOn) add(layout.brightness);
  if (before.warmth != after.warmth || before.lightOn != after.lightOn) add(layout.warmth);
  if (before.lightOn != after.lightOn || (before.warmth == 0) != (after.warmth == 0) ||
      before.bluetooth != after.bluetooth || before.wifiConnected != after.wifiConnected ||
      before.wifiActive != after.wifiActive || before.keySoundOn != after.keySoundOn ||
      before.tiltOn != after.tiltOn || before.touchOn != after.touchOn ||
      before.rotateRight != after.rotateRight || before.row1Count != after.row1Count ||
      before.extraCount != after.extraCount || before.plugins != after.plugins ||
      std::memcmp(before.shortcuts, after.shortcuts, sizeof(before.shortcuts)) ||
      std::memcmp(before.extraShortcuts, after.extraShortcuts, sizeof(before.extraShortcuts)) ||
      std::memcmp(before.appShortcuts, after.appShortcuts, sizeof(before.appShortcuts)))
    add(layout.tiles);
  if (std::strcmp(before.climate, after.climate)) add(climateRect(layout, width));
  // Unchanged model can still carry a pressed/released interaction style.
  return dirty.empty() ? fui::makeRect(0, 0, width, layout.bottom) : dirty;
}
}  // namespace quickui
