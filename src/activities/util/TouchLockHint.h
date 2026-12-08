#pragma once

#include <I18n.h>
#include <Memory.h>

#include <memory>

#include "ConfirmationActivity.h"
#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "apps_local/ui/TouchLock.h"

// Lock instructions for boards whose only way out of the touch lock is a
// button chord (Sticky: hold Up+Down). Shown on EVERY lock from the UI, BEFORE
// locking, while touch still works, so the user can read it and tap "Lock".
// Locking with the chord itself skips it: that user already knows the way.
namespace touchlockhint {

inline bool needed() {
  return touchlock::usesSideCombo() && !SETTINGS.touchScreenLocked;
}

inline std::unique_ptr<ConfirmationActivity> make(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  auto dialog = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_TOUCHSCREEN_LOCK),
                                                        tr(STR_TOUCH_LOCK_HINT_BODY), tr(STR_CANCEL),
                                                        tr(STR_TOUCH_LOCK_CONFIRM));
  if (dialog) dialog->useMessageBody();
  return dialog;
}

// The user confirmed the dialog: lock now.
inline void confirmLock(MappedInputManager& mappedInput) {
  SETTINGS.touchScreenLocked = 1;
  // The tap on "Lock" is still in flight; it must not land on the screen below.
  mappedInput.swallowCurrentTouch();
  mappedInput.resetHomeButtonInput();
  SETTINGS.saveToFile();
}

}  // namespace touchlockhint
