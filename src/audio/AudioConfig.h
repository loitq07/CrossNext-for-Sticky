#pragma once

// Minimal CrossFade LE Audio config for CrossNext Sticky TTS.
#ifndef CROSSFADE_AUDIO
#define CROSSFADE_AUDIO 0
#endif

#ifndef CROSSFADE_AUDIO_USB
#if CROSSFADE_AUDIO && !defined(SIMULATOR)
#define CROSSFADE_AUDIO_USB 1
#else
#define CROSSFADE_AUDIO_USB 0
#endif
#endif

#ifndef CROSSFADE_AUDIO_WIRED
#define CROSSFADE_AUDIO_WIRED 0
#endif

#ifndef CROSSFADE_AUDIO_LE
#define CROSSFADE_AUDIO_LE 0
#endif

#ifndef CF_DEV_TOOLS
#define CF_DEV_TOOLS 0
#endif

#ifndef CF_TEST_TOOLS
#define CF_TEST_TOOLS CF_DEV_TOOLS
#endif
