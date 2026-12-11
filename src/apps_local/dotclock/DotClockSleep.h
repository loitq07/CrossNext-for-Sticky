#pragma once

#include <cstdint>

class GfxRenderer;

// Dot-matrix clock as a sleep screen (SLEEP_SCREEN_MODE::DOT_CLOCK).
namespace dotclocksleep {
// Paints the clock, date, battery and (when the board has the sensor)
// temperature and humidity, then refreshes the panel.
void render(GfxRenderer& renderer);

// Deep-sleep timer for the next redraw, in microseconds; 0 when this is not the
// active sleep screen or the interval is "never".
uint64_t timerMicros();
}  // namespace dotclocksleep
