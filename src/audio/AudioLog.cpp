#include "AudioConfig.h"

#if CROSSFADE_AUDIO

#include "AudioLog.h"

#include <Arduino.h>
#include <Logging.h>

#include <cstdarg>
#include <cstdio>

namespace audio::log {

void line(const char* fmt, ...) {
  char buf[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  LOG_INF("AUDIO", "%s", buf);
}

void trace(const char* fmt, ...) {
  char buf[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  LOG_INF("AUDIO", "%s", buf);
}

void link(const char* text) {
  if (text && text[0]) LOG_DBG("LINK", "%s", text);
}

void flush() {}

}  // namespace audio::log

#endif  // CROSSFADE_AUDIO && CROSSFADE_AUDIO_LE
