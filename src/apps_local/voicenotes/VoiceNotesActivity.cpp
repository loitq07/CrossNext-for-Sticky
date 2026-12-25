#include "VoiceNotesActivity.h"

#include <Arduino.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>
#include <ctime>

#include "../../CrossPointSettings.h"
#include "../../HapticFeedback.h"
#include "../../WifiCredentialStore.h"
#include "../Shelf.h"
#include "../ui/Dashboard.h"
#include "../ui/ExtraIcons.h"
#include "../ui/PixelMenu.h"
#include "../ui/PixelMenuTheme.h"
#include "../ui/ToyboxFonts.h"
#include "../ui/ToyboxScreen.h"
#include "../ui/ToyboxTheme.h"

namespace voicenotes {

namespace {

namespace fui = freeink::ui;

enum Actions : fui::ActionId {
  ActionNone = 0,
  ActionBack = 1,
  ActionRecord = 2,
  ActionStop = 3,
  ActionCancel = 4,
  ActionReload = 5,
  ActionReset = 6
};

}  // namespace

VoiceNotesActivity::VoiceNotesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("VoiceNotes", renderer, mappedInput) {}

VoiceNotesActivity::~VoiceNotesActivity() {
  recorder_.stopRecording();
}

std::unique_ptr<Activity> VoiceNotesActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return std::make_unique<VoiceNotesActivity>(renderer, mappedInput);
}

void VoiceNotesActivity::onEnter() {
  Activity::onEnter();
  mappedInput.setEdgeBackEnabled(true);
  toybox::ensureFonts(renderer);

  loadConfig(config_);

  state_ = State::READY;
  statusMessage_ = tr(STR_VOICE_READY_MSG);
  requestUpdate();
}

void VoiceNotesActivity::onExit() {
  recorder_.stopRecording();
  Activity::onExit();
}

void VoiceNotesActivity::handleReloadConfig() {
  HalBuzzer::click(SETTINGS.buzzerVolume);
  loadConfig(config_);
  if (config_.apiKey.empty()) {
    errorMessage_ = tr(STR_VOICE_ERR_NO_KEY);
    state_ = State::ERROR_STATE;
  } else {
    state_ = State::READY;
  }
  requestUpdate();
}

void VoiceNotesActivity::startRecording() {
  if (state_ == State::RECORDING) return;

  if (config_.apiKey.empty()) {
    loadConfig(config_);
  }

  if (!recorder_.startRecording()) {
    state_ = State::ERROR_STATE;
    errorMessage_ = tr(STR_VOICE_ERR_MIC_HW);
    requestUpdate();
    return;
  }

  recordingStartMs_ = millis();
  state_ = State::RECORDING;
  lastRenderedSec_ = -1;
  lastRenderedLevel_ = -1;
  lastRenderMs_ = millis();
  requestUpdate();
}

std::string VoiceNotesActivity::saveAudioMemo() {
  Storage.ensureDirectoryExists("/notes");

  char filename[64];
  const time_t now = time(nullptr);
  struct tm t;
  if (now > 1600000000 && localtime_r(&now, &t)) {
    std::snprintf(filename, sizeof(filename), "/notes/Voice_%04d-%02d-%02d_%02d%02d%02d.wav", t.tm_year + 1900,
                  t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  } else {
    std::snprintf(filename, sizeof(filename), "/notes/Voice_Memo_%lu.wav", static_cast<unsigned long>(millis() / 1000));
  }

  if (recorder_.saveWav(filename)) {
    return filename;
  }
  return {};
}

void VoiceNotesActivity::finishRecordingAndTranscribe() {
  recorder_.stopRecording();

  const uint32_t dur = recorder_.durationMs();
  if (dur < 1200) {
    LOG_ERR("VOICE", "Recording too short: %u ms", static_cast<unsigned>(dur));
    state_ = State::ERROR_STATE;
    errorMessage_ = tr(STR_VOICE_ERR_TOO_SHORT);
    requestUpdate();
    return;
  }

  if (recorder_.recordedSamples() == 0 || recorder_.maxPeak() < 30) {
    LOG_ERR("VOICE", "Audio silence detected (maxPeak=%ld, samples=%u)",
            static_cast<long>(recorder_.maxPeak()), static_cast<unsigned>(recorder_.recordedSamples()));
    state_ = State::ERROR_STATE;
    errorMessage_ = tr(STR_VOICE_ERR_SILENCE);
    requestUpdate();
    return;
  }

  const std::string wavPath = saveAudioMemo();
  if (!wavPath.empty()) {
    lastSavedPath_ = wavPath;
  }

  // Offline voice memo mode when no Groq API key is configured.
  if (config_.apiKey.empty()) {
    char msg[160];
    std::snprintf(msg, sizeof(msg), "Offline voice memo (%us). Set Groq API key in /settings/voice_ai.json for text transcription.",
                  static_cast<unsigned>(dur / 1000));
    transcribedText_ = msg;
    state_ = State::RESULT;
    requestUpdate();
    return;
  }

  state_ = State::TRANSCRIBING;
  statusMessage_ = tr(STR_VOICE_SENDING);
  requestUpdateAndWait();

  if (WiFi.status() != WL_CONNECTED) {
    const std::string lastSsid = WIFI_STORE.getLastConnectedSsid();
    if (!lastSsid.empty()) {
      auto cred = WIFI_STORE.findCredential(lastSsid);
      if (cred.has_value()) {
        LOG_INF("VOICE", "Connecting to Wi-Fi (%s)...", cred->ssid.c_str());
        WiFi.begin(cred->ssid.c_str(), cred->password.c_str());
        const uint32_t startWait = millis();
        while (WiFi.status() != WL_CONNECTED && (millis() - startWait < 8000)) {
          delay(100);
        }
      }
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    // Preserve the recorded audio memo even when Wi-Fi is offline.
    char msg[160];
    std::snprintf(msg, sizeof(msg), "Wi-Fi offline - audio memo saved (%us).",
                  static_cast<unsigned>(dur / 1000));
    transcribedText_ = msg;
    state_ = State::RESULT;
    requestUpdate();
    return;
  }

  const TranscribeResult res = transcribeAudio(config_, recorder_.pcmData(), recorder_.recordedBytes());

  if (res.status == TranscribeStatus::SUCCESS) {
    // Filter out known Whisper YouTube outro hallucinations unconditionally
    std::string lower = res.text;
    for (char& c : lower) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));

    bool isHallucination = false;
    if (lower.find("subscribe") != std::string::npos ||
        lower.find("ghiền mì gõ") != std::string::npos ||
        lower.find("ghien mi go") != std::string::npos ||
        lower.find("nghiền mì gõ") != std::string::npos ||
        lower.find("la la school") != std::string::npos ||
        lower.find("đăng ký kênh") != std::string::npos ||
        lower.find("dang ky kenh") != std::string::npos ||
        lower.find("kênh youtube") != std::string::npos ||
        lower.find("video hấp dẫn") != std::string::npos ||
        lower.find("cảm ơn các bạn đã theo dõi") != std::string::npos ||
        lower.find("like và chia sẻ") != std::string::npos) {
      isHallucination = true;
    }

    if (isHallucination) {
      LOG_ERR("VOICE", "Filtered Whisper hallucination: %s", res.text.c_str());
      state_ = State::ERROR_STATE;
      errorMessage_ = tr(STR_VOICE_ERR_UNCLEAR);
    } else {
      transcribedText_ = res.text;
      state_ = State::RESULT;
      saveTranscribedNote();
    }
  } else {
    state_ = State::ERROR_STATE;
    errorMessage_ = res.errorMessage;
  }

  requestUpdate();
}

void VoiceNotesActivity::cancelRecording() {
  recorder_.stopRecording();
  state_ = State::READY;
  statusMessage_ = tr(STR_VOICE_CANCELED);
  requestUpdate();
}

void VoiceNotesActivity::saveTranscribedNote() {
  if (transcribedText_.empty()) return;

  Storage.ensureDirectoryExists("/notes");

  char filename[64];
  const time_t now = time(nullptr);
  struct tm t;
  if (now > 1600000000 && localtime_r(&now, &t)) {
    std::snprintf(filename, sizeof(filename), "/notes/Voice_%04d-%02d-%02d_%02d%02d%02d.md", t.tm_year + 1900,
                  t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  } else {
    std::snprintf(filename, sizeof(filename), "/notes/Voice_Note_%lu.md", static_cast<unsigned long>(millis() / 1000));
  }

  std::string content = tr(STR_VOICE_MD_HEADING);
  content += transcribedText_;
  content += tr(STR_VOICE_MD_FOOTER);

  if (Storage.writeFile(filename, String(content.c_str()))) {
    lastSavedPath_ = filename;
    LOG_INF("VOICE", "Saved note to %s", filename);
  } else {
    LOG_ERR("VOICE", "Failed to save note to %s", filename);
  }
}

void VoiceNotesActivity::handleAction(fui::ActionId action) {
  switch (action) {
    case ActionBack:
      if (state_ == State::READY) {
        shelf::leave(renderer, mappedInput);
      } else {
        state_ = State::READY;
        requestUpdate();
      }
      break;

    case ActionRecord:
      startRecording();
      break;

    case ActionStop:
      if (millis() - recordingStartMs_ < 1200) {
        LOG_INF("VOICE", "Premature stop click ignored (debounce)");
        return;
      }
      finishRecordingAndTranscribe();
      break;

    case ActionCancel:
      cancelRecording();
      break;

    case ActionReload:
      handleReloadConfig();
      break;

    case ActionReset:
      state_ = State::READY;
      requestUpdate();
      break;

    default:
      break;
  }
}

void VoiceNotesActivity::handleInput() {
  const bool backPressed = mappedInput.wasPressed(MappedInputManager::Button::Back) ||
                           mappedInput.wasReleased(MappedInputManager::Button::Back);
  const bool confirmPressed = mappedInput.wasPressed(MappedInputManager::Button::Confirm);
  if (backPressed) {
    if (state_ == State::RECORDING) {
      cancelRecording();
    } else if (state_ == State::RESULT || state_ == State::ERROR_STATE) {
      state_ = State::READY;
      requestUpdate();
    } else {
      shelf::leave(renderer, mappedInput);
    }
    return;
  }

  if (confirmPressed) {
    haptic_feedback::touchAction();
    if (state_ == State::READY) {
      startRecording();
    } else if (state_ == State::RECORDING) {
      if (millis() - recordingStartMs_ >= 1200) {
        finishRecordingAndTranscribe();
      }
    } else if (state_ == State::RESULT || state_ == State::ERROR_STATE) {
      state_ = State::READY;
      requestUpdate();
    }
    return;
  }

  int tapX = 0, tapY = 0;
  if (mappedInput.wasScreenTapped(tapX, tapY)) {
    fui::InputSnapshot tap;
    tap.touchReleased = true;
    tap.touchX = tapX;
    tap.touchY = tapY;
    const auto event = interactions_.route(tap);
    if (event.action) {
      if (event.action == ActionStop && millis() - recordingStartMs_ < 1200) {
        LOG_INF("VOICE", "Tap Stop ignored: premature debounce");
        return;
      }
      haptic_feedback::touchAction();
      handleAction(event.action);
      return;
    }
  }
}

void VoiceNotesActivity::loop() {
  handleInput();

  if (state_ == State::RECORDING) {
    recorder_.update();

    if (!recorder_.isRecording()) {
      finishRecordingAndTranscribe();
      return;
    }

    // Only refresh display ONCE PER SECOND to avoid blocking touch input with E-Ink refreshes
    const int sec = static_cast<int>(recorder_.durationMs() / 1000);
    if (sec != lastRenderedSec_) {
      lastRenderedSec_ = sec;
      requestUpdate(true);
    }
  }
}

void VoiceNotesActivity::render(RenderLock&&) {
  interactions_.clear();
  renderer.clearScreen();

  auto target = toybox::makeTarget(renderer);
  pixelui::bindFonts(target, renderer, I18N.getLanguage() != Language::EN);

  const fui::InputSnapshot noInput{};
  toybox::Frame frame(target, target.deviceContext(), noInput, interactions_);
  toybox::Screen screen(frame);

  // Chrome Header
  pixelui::Header header;
  header.title = tr(STR_VOICE_TITLE);
  header.back = screen.device().hasTouch;
  header.wifi = (WiFi.status() == WL_CONNECTED);
  if (state_ == State::RECORDING) {
    header.rightLabel = "REC";
  }
  pixelui::header(screen, header);

  const auto body = pixelui::geometry(screen.device()).body;
  constexpr int kPad = 6;
  const int contentW = body.width - 2 * kPad;
  const int startX = body.x + kPad;

  switch (state_) {
    case State::READY: {
      if (config_.apiKey.empty()) {
        // --- OFFLINE MEMO + SETUP GUIDE SCREEN ---
        const auto recBox = fui::makeRect(startX, body.y + 6, contentW, 68);
        dashboard::action(screen, recBox, tr(STR_VOICE_START_REC), ActionRecord, &extra_mic_32, true);

        const auto noticeRect = fui::makeRect(startX, recBox.bottom() + 10, contentW, 40);
        dashboard::button(screen, noticeRect, tr(STR_VOICE_KEY_REQ), ActionReload, 0, false);

        const int guideH = std::min(280, static_cast<int>(body.height) - 260);
        const auto guideBox = fui::makeRect(startX, noticeRect.bottom() + 10, contentW, guideH);
        dashboard::frame(screen, guideBox, 2);

        int textY = guideBox.y + 12;
        const int innerW = guideBox.width - 24;
        const int innerX = guideBox.x + 12;

        // Step 1
        dashboard::text(screen, fui::makeRect(innerX, textY, innerW, 22), tr(STR_VOICE_STEP1_TITLE), pixelui::kSmall,
                        fui::TextAlign::Left);
        textY += 22;
        dashboard::prose(screen, fui::makeRect(innerX, textY, innerW, 44), tr(STR_VOICE_STEP1_BODY),
                         fui::TextAlign::Left, 3);
        textY += 50;

        // Step 2
        dashboard::text(screen, fui::makeRect(innerX, textY, innerW, 22), tr(STR_VOICE_STEP2_TITLE), pixelui::kSmall,
                        fui::TextAlign::Left);
        textY += 22;
        dashboard::prose(screen, fui::makeRect(innerX, textY, innerW, 44), tr(STR_VOICE_STEP2_BODY),
                         fui::TextAlign::Left, 3);
        textY += 50;

        // Step 3
        dashboard::text(screen, fui::makeRect(innerX, textY, innerW, 22), tr(STR_VOICE_STEP3_TITLE), pixelui::kSmall,
                        fui::TextAlign::Left);
        textY += 22;
        dashboard::prose(screen, fui::makeRect(innerX, textY, innerW, 44), tr(STR_VOICE_STEP3_BODY),
                         fui::TextAlign::Left, 3);

        // Action Reload Button
        const auto reloadRect = fui::makeRect(startX, guideBox.bottom() + 12, contentW, 52);
        dashboard::action(screen, reloadRect, tr(STR_VOICE_KEY_RELOAD), ActionReload, nullptr, false);

        // Back to Menu Button
        const auto backRect = fui::makeRect(startX, reloadRect.bottom() + 10, contentW, 46);
        dashboard::button(screen, backRect, tr(STR_VOICE_BACK_MENU), ActionBack, 0, false);
      } else {
        // --- READY SCREEN ---
        const auto infoBox = fui::makeRect(startX, body.y + 8, contentW, 200);
        dashboard::frame(screen, infoBox, 2);

        dashboard::text(screen, fui::makeRect(infoBox.x + 12, infoBox.y + 14, infoBox.width - 24, 28),
                        tr(STR_VOICE_CARD_TITLE), pixelui::kBody, fui::TextAlign::Left);
        screen.target().line({int16_t(infoBox.x + 12), int16_t(infoBox.y + 46)},
                             {int16_t(infoBox.right() - 12), int16_t(infoBox.y + 46)}, 1,
                             fui::Paint::solid(fui::Color::Black));

        dashboard::text(screen, fui::makeRect(infoBox.x + 14, infoBox.y + 56, infoBox.width - 28, 22),
                        tr(STR_VOICE_INFO_MODEL), pixelui::kSmall, fui::TextAlign::Left);
        dashboard::text(screen, fui::makeRect(infoBox.x + 14, infoBox.y + 84, infoBox.width - 28, 22),
                        tr(STR_VOICE_INFO_LANG), pixelui::kSmall, fui::TextAlign::Left);
        dashboard::text(screen, fui::makeRect(infoBox.x + 14, infoBox.y + 112, infoBox.width - 28, 22),
                        tr(STR_VOICE_INFO_SAVE), pixelui::kSmall, fui::TextAlign::Left);

        if (!lastSavedPath_.empty()) {
          dashboard::text(screen, fui::makeRect(infoBox.x + 14, infoBox.y + 148, infoBox.width - 28, 20),
                          tr(STR_VOICE_LAST_SAVED), pixelui::kSmall, fui::TextAlign::Left);
          dashboard::text(screen, fui::makeRect(infoBox.x + 14, infoBox.y + 170, infoBox.width - 28, 20),
                          lastSavedPath_.c_str(), pixelui::kSmall, fui::TextAlign::Left);
        }

        // Prominent Record Action Button
        const auto recBox = fui::makeRect(startX, infoBox.bottom() + 28, contentW, 80);
        dashboard::action(screen, recBox, tr(STR_VOICE_START_REC), ActionRecord, &extra_mic_32, true);

        // Subtext hint
        dashboard::text(screen, fui::makeRect(startX, recBox.bottom() + 10, contentW, 26), tr(STR_VOICE_TAP_HINT),
                        pixelui::kSmall, fui::TextAlign::Center);

        // Back button at bottom
        const auto backRect = fui::makeRect(startX, body.bottom() - 56, contentW, 48);
        dashboard::button(screen, backRect, tr(STR_VOICE_BACK_MENU), ActionBack, 0, false);
      }
      break;
    }

    case State::RECORDING: {
      // --- RECORDING SCREEN ---
      const auto cardBox = fui::makeRect(startX, body.y + 16, contentW, 260);
      dashboard::frame(screen, cardBox, 2);

      // Title
      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 18, cardBox.width - 24, 28),
                      tr(STR_VOICE_RECORDING), pixelui::kBody, fui::TextAlign::Center);

      // Big Timer
      const int sec = static_cast<int>(recorder_.durationMs() / 1000);
      char timeBuf[32];
      const int maxSec = recorder_.maxSeconds();
      std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d / %02d:%02d", sec / 60, sec % 60, maxSec / 60,
                    maxSec % 60);
      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 60, cardBox.width - 24, 48),
                      timeBuf, pixelui::kTitle, fui::TextAlign::Center);

      // Audio Level Bar
      const auto meterFrame = fui::makeRect(cardBox.x + 28, cardBox.y + 130, cardBox.width - 56, 18);
      screen.target().stroke(meterFrame, fui::Paint::solid(fui::Color::Black), 2);
      const int curLvl = std::min(100, std::max(0, recorder_.audioLevel()));
      const int fillW = (meterFrame.width - 4) * curLvl / 100;
      if (fillW > 0) {
        screen.target().fill(fui::makeRect(meterFrame.x + 2, meterFrame.y + 2, fillW, meterFrame.height - 4),
                             fui::Paint::solid(fui::Color::Black));
      }

      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 165, cardBox.width - 24, 22),
                      tr(STR_VOICE_SPEAK_HINT), pixelui::kSmall, fui::TextAlign::Center);
      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 195, cardBox.width - 24, 22),
                      tr(STR_VOICE_STOP_HINT), pixelui::kSmall, fui::TextAlign::Center);

      // Stop & Transcribe Button
      const auto stopBox = fui::makeRect(startX, cardBox.bottom() + 24, contentW, 68);
      dashboard::button(screen, stopBox, tr(STR_VOICE_FINISH_BTN), ActionStop, 0, true);

      // Cancel Button
      const auto cancelBox = fui::makeRect(startX, stopBox.bottom() + 14, contentW, 50);
      dashboard::button(screen, cancelBox, tr(STR_VOICE_CANCEL_BTN), ActionCancel, 0, false);
      break;
    }

    case State::TRANSCRIBING: {
      // --- TRANSCRIBING SCREEN ---
      const auto cardBox = fui::makeRect(startX, body.y + 80, contentW, 200);
      dashboard::frame(screen, cardBox, 2);

      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 30, cardBox.width - 24, 32),
                      tr(STR_VOICE_TRANSCRIBING), pixelui::kTitle, fui::TextAlign::Center);
      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 80, cardBox.width - 24, 26),
                      tr(STR_VOICE_SENDING), pixelui::kBody, fui::TextAlign::Center);
      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 120, cardBox.width - 24, 22),
                      tr(STR_VOICE_WAIT_HINT), pixelui::kSmall, fui::TextAlign::Center);
      break;
    }

    case State::RESULT: {
      // --- RESULT SCREEN ---
      const auto cardBox = fui::makeRect(startX, body.y + 8, contentW, std::min(400, static_cast<int>(body.height) - 150));
      dashboard::frame(screen, cardBox, 2);

      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 12, cardBox.width - 24, 26),
                      tr(STR_VOICE_RESULT_TITLE), pixelui::kBody, fui::TextAlign::Left);
      screen.target().line({int16_t(cardBox.x + 12), int16_t(cardBox.y + 42)},
                           {int16_t(cardBox.right() - 12), int16_t(cardBox.y + 42)}, 1,
                           fui::Paint::solid(fui::Color::Black));

      // Transcribed text prose
      const auto textBox = fui::makeRect(cardBox.x + 12, cardBox.y + 52, cardBox.width - 24, cardBox.height - 100);
      dashboard::prose(screen, textBox, transcribedText_.c_str(), fui::TextAlign::Left, 8);

      // Note path at bottom of card
      if (!lastSavedPath_.empty()) {
        std::string savedLabel = std::string(tr(STR_VOICE_SAVED_TO)) + lastSavedPath_;
        dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.bottom() - 32, cardBox.width - 24, 22),
                        savedLabel.c_str(), pixelui::kSmall, fui::TextAlign::Left);
      }

      // Next Action buttons
      const auto newRecBox = fui::makeRect(startX, cardBox.bottom() + 18, contentW, 60);
      dashboard::button(screen, newRecBox, tr(STR_VOICE_REC_AGAIN), ActionRecord, 0, true, &extra_mic_32);

      const auto doneBox = fui::makeRect(startX, newRecBox.bottom() + 12, contentW, 48);
      dashboard::button(screen, doneBox, tr(STR_VOICE_DONE_MENU), ActionBack, 0, false);
      break;
    }

    case State::ERROR_STATE: {
      // --- ERROR SCREEN ---
      const auto cardBox = fui::makeRect(startX, body.y + 40, contentW, 260);
      dashboard::frame(screen, cardBox, 2);

      dashboard::text(screen, fui::makeRect(cardBox.x + 12, cardBox.y + 20, cardBox.width - 24, 30),
                      tr(STR_VOICE_ERROR_TITLE), pixelui::kBody, fui::TextAlign::Center);
      screen.target().line({int16_t(cardBox.x + 20), int16_t(cardBox.y + 54)},
                           {int16_t(cardBox.right() - 20), int16_t(cardBox.y + 54)}, 1,
                           fui::Paint::solid(fui::Color::Black));

      const auto errBox = fui::makeRect(cardBox.x + 16, cardBox.y + 70, cardBox.width - 32, 140);
      dashboard::prose(screen, errBox, errorMessage_.c_str(), fui::TextAlign::Center, 5);

      const auto okBox = fui::makeRect(startX, cardBox.bottom() + 24, contentW, 56);
      dashboard::button(screen, okBox, tr(STR_VOICE_GO_BACK), ActionReset, 0, true);
      break;
    }
  }

  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

}  // namespace voicenotes
