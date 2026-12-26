#if CROSSNEXT_TTS_LE
#include "ReaderTts.h"

#include <Arduino.h>
#include <Epub/Page.h>
#include <Epub/blocks/TextBlock.h>
#include <Logging.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#include "EspeakTts.h"
#include "audio/AudioOutput.h"
#include "audio/LeStatusLine.h"
#include "leaudio/LeAudioRadio.h"

namespace readertts {

namespace {
constexpr unsigned long kEmptyPageDelayMs = 1200;
constexpr unsigned long kStartTimeoutMs = 20000;
constexpr unsigned long kFastFinishMinMs = 250;
constexpr unsigned long kRestartTimeoutMs = 3000;
constexpr int kRatePresets[] = {130, 160, 175, 200, 225, 250};
constexpr int kVolumePresets[] = {40, 60, 80, 100};

bool isAsciiSpace(const char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

void trimTrailingSpaces(std::string& s) {
  while (!s.empty() && isAsciiSpace(s.back())) {
    s.pop_back();
  }
}
}  // namespace

bool hasSpeakableText(std::string_view text) {
  for (unsigned char c : text) {
    if (std::isalnum(c) || c >= 0x80) return true;
  }
  return false;
}

const char* resolveVoice(const VoiceMode mode, std::string_view bookLang) {
  if (mode == VoiceMode::Vi) return "vi";
  if (mode == VoiceMode::En) return "en";
  if (bookLang.size() >= 2) {
    const char c0 = static_cast<char>(std::tolower(static_cast<unsigned char>(bookLang[0])));
    const char c1 = static_cast<char>(std::tolower(static_cast<unsigned char>(bookLang[1])));
    const bool boundary = bookLang.size() == 2 || bookLang[2] == '-' || bookLang[2] == '_';
    if (c0 == 'v' && c1 == 'i' && boundary) return "vi";
  }
  return "en";
}

std::string extractPageText(const Page& page) {
  std::string out;
  out.reserve(1024);
  bool prevSoftHyphen = false;

  for (const auto& element : page.elements) {
    if (!element || element->getTag() != TAG_PageLine) continue;
    const auto& line = static_cast<const PageLine&>(*element);
    const auto* block = line.getBlock();
    if (!block || !block->valid() || block->wordCount() == 0) continue;

    if (!out.empty() && !prevSoftHyphen) {
      out.push_back(block->wordStartsParagraph(0) ? '\n' : ' ');
    }
    prevSoftHyphen = false;

    const uint16_t count = block->wordCount();
    for (uint16_t i = 0; i < count; ++i) {
      const char* word = block->wordText(i);
      if (!word || !word[0]) continue;
      if (i > 0 && !out.empty() && !isAsciiSpace(out.back())) {
        out.push_back(' ');
      }
      const size_t len = block->wordTextLen(i);
      const bool lineEndSoftHyphen = (i + 1 == count) && block->wordHasDiscretionaryHyphen(i);
      if (lineEndSoftHyphen && len > 0 && word[len - 1] == '-') {
        out.append(word, len - 1);
        prevSoftHyphen = true;
      } else {
        out.append(word, len);
        if (lineEndSoftHyphen) prevSoftHyphen = true;
      }
    }
  }

  trimTrailingSpaces(out);
  return out;
}

bool Controller::start() {
  auto& tts = ttsdemo::EspeakTts::instance();
  if (!tts.begin()) {
    errorText = tts.lastError()[0] ? tts.lastError() : "eSpeak init failed";
    return false;
  }
  active = true;
  startedLeRadio = true;
  phase = Phase::Idle;
  lastSpine = -1;
  lastPage = -1;
  phaseAt = millis();
  pendingText.clear();
  errorText.clear();
  return true;
}

void Controller::stop(const bool shutdownRadio) {
  auto& tts = ttsdemo::EspeakTts::instance();
  tts.stop();
  active = false;
  phase = Phase::Idle;
  lastSpine = -1;
  lastPage = -1;
  pendingText.clear();
  if (shutdownRadio) {
    tts.end();
    if (startedLeRadio) {
      leaudio::off();
      startedLeRadio = false;
    }
  }
}

void Controller::onManualPageChanged() {
  if (!active) return;
  ttsdemo::EspeakTts::instance().stop();
  lastSpine = -1;
  lastPage = -1;
  pendingText.clear();
  phase = Phase::Idle;
  phaseAt = millis();
}

void Controller::onPageRendered(const int spineIndex, const int pageIndex, const Page& page,
                                const std::string_view bookLang) {
  if (!active) return;
  if (spineIndex == lastSpine && pageIndex == lastPage && phase != Phase::Idle) return;

  lastSpine = spineIndex;
  lastPage = pageIndex;
  pendingText = extractPageText(page);
  phaseAt = millis();

  if (!hasSpeakableText(pendingText)) {
    pendingText.clear();
    phase = Phase::EmptyDelay;
    LOG_DBG("RTTS", "Page %d:%d has no text, advancing after pause", spineIndex, pageIndex);
    return;
  }

  auto& tts = ttsdemo::EspeakTts::instance();
  if (tts.state() == ttsdemo::EspeakTts::State::Speaking) {
    tts.stop();
    phase = Phase::WaitRestart;
    return;
  }

  baselineChanges = tts.changes();
  tts.say(pendingText, resolveVoice(voiceMode, bookLang));
  pendingText.clear();
  phase = Phase::WaitStart;
}

TickAction Controller::tick(const std::string_view bookLang) {
  if (!active) return TickAction::None;

  auto& tts = ttsdemo::EspeakTts::instance();
  const auto st = tts.state();
  const unsigned long now = millis();

  switch (phase) {
    case Phase::Idle:
      return TickAction::None;

    case Phase::EmptyDelay:
      if (now - phaseAt >= kEmptyPageDelayMs) {
        phase = Phase::Idle;
        return TickAction::AdvancePage;
      }
      return TickAction::None;

    case Phase::WaitRestart:
      if (st == ttsdemo::EspeakTts::State::Failed) {
        errorText = tts.lastError()[0] ? tts.lastError() : "TTS failed";
        stop(false);
        return TickAction::StoppedWithError;
      }
      if (st != ttsdemo::EspeakTts::State::Speaking) {
        baselineChanges = tts.changes();
        tts.say(pendingText, resolveVoice(voiceMode, bookLang));
        pendingText.clear();
        phase = Phase::WaitStart;
        phaseAt = now;
        return TickAction::None;
      }
      if (now - phaseAt >= kRestartTimeoutMs) {
        baselineChanges = tts.changes();
        tts.say(pendingText, resolveVoice(voiceMode, bookLang));
        pendingText.clear();
        phase = Phase::WaitStart;
        phaseAt = now;
      }
      return TickAction::None;

    case Phase::WaitStart:
      if (st == ttsdemo::EspeakTts::State::Failed) {
        errorText = tts.lastError()[0] ? tts.lastError() : "LE Audio connect failed";
        stop(false);
        return TickAction::StoppedWithError;
      }
      if (st == ttsdemo::EspeakTts::State::Speaking) {
        phase = Phase::Speaking;
        phaseAt = now;
        return TickAction::None;
      }
      if (st == ttsdemo::EspeakTts::State::Ready && tts.changes() != baselineChanges &&
          now - phaseAt >= kFastFinishMinMs) {
        if (tts.lastSpeakFailed()) {
          errorText = tts.lastNote();
          if (errorText.empty()) errorText = "TTS playback failed";
          stop(false);
          return TickAction::StoppedWithError;
        }
        phase = Phase::Idle;
        return TickAction::AdvancePage;
      }
      if (now - phaseAt >= kStartTimeoutMs) {
        errorText = "TTS start timeout";
        stop(false);
        return TickAction::StoppedWithError;
      }
      return TickAction::None;

    case Phase::Speaking:
      if (st == ttsdemo::EspeakTts::State::Failed) {
        errorText = tts.lastError()[0] ? tts.lastError() : "LE Audio stream lost";
        stop(false);
        return TickAction::StoppedWithError;
      }
      if (st == ttsdemo::EspeakTts::State::Ready) {
        if (tts.lastSpeakFailed()) {
          errorText = tts.lastNote();
          if (errorText.empty()) errorText = "TTS playback failed";
          stop(false);
          return TickAction::StoppedWithError;
        }
        phase = Phase::Idle;
        return TickAction::AdvancePage;
      }
      return TickAction::None;
  }
  return TickAction::None;
}

void Controller::cycleVoice() {
  switch (voiceMode) {
    case VoiceMode::Auto:
      voiceMode = VoiceMode::Vi;
      break;
    case VoiceMode::Vi:
      voiceMode = VoiceMode::En;
      break;
    case VoiceMode::En:
      voiceMode = VoiceMode::Auto;
      break;
  }
}

void Controller::cycleRate() {
  auto& tts = ttsdemo::EspeakTts::instance();
  const int cur = tts.rate();
  for (size_t i = 0; i < std::size(kRatePresets); ++i) {
    if (cur < kRatePresets[i]) {
      tts.setRate(kRatePresets[i]);
      return;
    }
  }
  tts.setRate(kRatePresets[0]);
}

void Controller::cycleVolume() {
  auto& out = audio::Output::get();
  const int cur = out.volume();
  for (size_t i = 0; i < std::size(kVolumePresets); ++i) {
    if (cur < kVolumePresets[i]) {
      out.setVolume(kVolumePresets[i]);
      return;
    }
  }
  out.setVolume(kVolumePresets[0]);
}

const char* Controller::statusTag(const std::string_view bookLang, char* out, const size_t size) const {
  if (!out || size == 0) return "";
  const char* v = resolveVoice(voiceMode, bookLang);
  const char* prefix =
      (audio::Output::supportsWiredUsb() && audio::Output::get().route() == audio::OutputRoute::Usb) ? "USB" : "TTS";
  std::snprintf(out, size, "%s:%c%c", prefix, std::toupper(static_cast<unsigned char>(v[0])),
                std::toupper(static_cast<unsigned char>(v[1])));
  return out;
}

}  // namespace readertts

#endif  // CROSSNEXT_TTS_LE
