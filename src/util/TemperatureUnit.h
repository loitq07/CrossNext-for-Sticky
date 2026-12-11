#pragma once

// One temperature unit for the whole UI (Settings -> Display -> Temperature
// unit). Sensors and the forecast report Celsius; everything shown to a person
// goes through here.

#include <cstddef>
#include <cstdio>

#include "CrossPointSettings.h"

namespace tempunit {

inline bool fahrenheit() { return SETTINGS.temperatureUnit == CrossPointSettings::TEMP_FAHRENHEIT; }

inline float fromCelsius(const float celsius) { return fahrenheit() ? celsius * 9.0f / 5.0f + 32.0f : celsius; }

inline char symbol() { return fahrenheit() ? 'F' : 'C'; }

// "27.5°C" / "81.5°F" (UTF-8 degree sign).
inline void format(char* out, const size_t size, const float celsius) {
  std::snprintf(out, size, "%.1f\xC2\xB0%c", static_cast<double>(fromCelsius(celsius)), symbol());
}

}  // namespace tempunit
