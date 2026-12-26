#include "DotClockSleep.h"

#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalEnvironmentSensor.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <ctime>

#if !defined(SIMULATOR)
#include <BatteryMonitor.h>
#include <HalPowerManager.h>
#endif

#include "CrossPointSettings.h"
#include "DotClockLayout.h"
#include "fontIds.h"
#include "util/DateFormat.h"
#include "util/TemperatureUnit.h"

namespace dotclocksleep {
namespace {
// A timer wake boots, then paints a few seconds later. The clock reads a little
// ahead of "now" so the glass shows the minute the wake was aimed at, and the
// timer is aimed that same amount early.
constexpr int kLeadSeconds = 8;
constexpr int kMinDelaySeconds = 20;

// Local wall time, `ahead` seconds from now. The running system time wins; the
// RTC answers only while the system time is unset.
bool localNow(struct tm& out, const int ahead) {
  time_t now = std::time(nullptr);
  if (now > 0) {
    now += ahead;
    if (localtime_r(&now, &out) && out.tm_year >= 120) return true;
  }
  return halClock.localTime(out) && out.tm_year >= 120;
}

// The checked read: HalPowerManager's cached percentage is the 0 it was born
// with on a timer wake. A cell at 0 mV is no reading rather than an empty one.
int readBatteryPercent() {
#if defined(SIMULATOR)
  return -1;
#else
  static const BatteryMonitor battery;
  if (battery.hasAdcBackend() && !battery.hasGaugeBackend() && !battery.hasM5Pm1Backend()) {
    if (battery.readMillivolts() == 0) return -1;
    return static_cast<int>(powerManager.getBatteryPercentage());
  }
  uint16_t percent = 0;
  if (!battery.readPercentageChecked(percent)) return -1;
  if (percent == 0 && battery.readMillivolts() == 0) return -1;
  return static_cast<int>(percent);
#endif
}

dotclock::Model buildModel() {
  dotclock::Model model;

  struct tm local{};
  if (localNow(local, kLeadSeconds)) {
    const bool twelve = SETTINGS.clockFormat == 1;
    const int hour = twelve ? (local.tm_hour + 11) % 12 + 1 : local.tm_hour;
    if (twelve) {
      std::snprintf(model.hh, sizeof(model.hh), "%2d", hour);
    } else {
      std::snprintf(model.hh, sizeof(model.hh), "%02d", hour);
    }
    std::snprintf(model.mm, sizeof(model.mm), "%02d", local.tm_min);

    // Day and month only, in the order the device's date format uses; the
    // year is on the Home screen, not on a clock.
    const unsigned day = static_cast<unsigned>(local.tm_mday);
    const unsigned month = static_cast<unsigned>(local.tm_mon + 1);
    if (dateformat::fromStored(SETTINGS.dateFormat) == dateformat::Order::DayMonthYear) {
      std::snprintf(model.date, sizeof(model.date), "%02u.%02u", day, month);
    } else {
      std::snprintf(model.date, sizeof(model.date), "%02u.%02u", month, day);
    }
  }

  model.battery = readBatteryPercent();

  HalEnvironmentSensor::Reading sensor;
  if (halEnvironmentSensor.read(sensor)) {
    model.climate = true;
    std::snprintf(model.temp, sizeof(model.temp), "%.1f^%c", static_cast<double>(tempunit::fromCelsius(sensor.tempC)),
                  tempunit::symbol());
    std::snprintf(model.humidity, sizeof(model.humidity), "%d%%",
                  std::clamp(static_cast<int>(sensor.humidityPct + 0.5f), 0, 100));
  }
  return model;
}

// Draws each dot into the frame buffer. Big dots are round; the small ones are
// a 2-3 px rounded square, which is as round as they can be.
struct RendererSink {
  const GfxRenderer& renderer;

  void dot(const int cx, const int cy, const int diameter, const bool ghost) const {
    const int x = cx - diameter / 2;
    const int y = cy - diameter / 2;
    if (diameter >= 8) {
      if (ghost) {
        // Unlit dots keep the full size but are fainter than LightGray (1 pixel
        // in 4): 1 pixel in 9, so the lit digits stand out.
        const int d2 = diameter * diameter;
        for (int j = 0; j < diameter; ++j) {
          for (int i = 0; i < diameter; ++i) {
            const int px = x + i;
            const int py = y + j;
            if (px % 3 != 0 || py % 3 != 0) continue;
            const int ox = 2 * i - (diameter - 1);
            const int oy = 2 * j - (diameter - 1);
            if (ox * ox + oy * oy <= d2) renderer.drawPixel(px, py, true);
          }
        }
      } else {
        renderer.fillRoundedRect(x, y, diameter, diameter, diameter / 2, Color::Black);
      }
    } else if (!ghost) {
      renderer.fillRect(x + 1, y, diameter - 2, diameter, true);
      renderer.fillRect(x, y + 1, diameter, diameter - 2, true);
    }
  }
};
}  // namespace

void render(GfxRenderer& renderer) {
  const auto model = buildModel();
  renderer.clearScreen();
  dotclock::compose(model, renderer.getScreenWidth(), renderer.getScreenHeight(), RendererSink{renderer});

  // 12-hour mode needs its AM/PM, or 3:52 is a guess. Real text, top centre,
  // large enough to read.
  if (SETTINGS.clockFormat == 1 && model.hh[0] != '-') {
    struct tm local{};
    if (localNow(local, kLeadSeconds)) {
      const char* suffix = local.tm_hour < 12 ? tr(STR_CLOCK_AM) : tr(STR_CLOCK_PM);
      renderer.drawCenteredText(UI_10_FONT_ID, renderer.getScreenHeight() / 16, suffix);
    }
  }
  renderer.displayBuffer(HalDisplay::HALF_REFRESH);
}

uint64_t timerMicros() {
  if (SETTINGS.sleepScreen != CrossPointSettings::DOT_CLOCK || !SETTINGS.sleepClockMinutes) return 0;
  const int period = SETTINGS.sleepClockMinutes * 60;

  struct tm local{};
  int delay = period;
  if (localNow(local, 0)) {
    const int secondOfDay = local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec;
    // Wake just before the next multiple of the interval, so the redraw lands on it.
    delay = period - (secondOfDay % period) - kLeadSeconds;
    if (delay < kMinDelaySeconds) delay += period;
  }
  return static_cast<uint64_t>(delay) * 1000000ULL;
}

}  // namespace dotclocksleep
