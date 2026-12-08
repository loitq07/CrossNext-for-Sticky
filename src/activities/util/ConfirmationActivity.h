#pragma once
#include <functional>
#include <string>

#include "activities/Activity.h"
#include "components/OptionPopup.h"

class ConfirmationActivity : public Activity {
 private:
  // Input data
  std::string heading;
  std::string body;

  OptionPopup confirmPopup;
  bool acknowledgeOnly;
  bool messageBody = false;
  std::string cancelLabel, confirmLabel;

 public:
  ConfirmationActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const std::string& heading,
                       const std::string& body, bool acknowledgeOnly = false);

  ConfirmationActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const std::string& heading,
                       const std::string& body, const std::string& cancelLabel, const std::string& confirmLabel);

  // Show the body as a wrapped paragraph (instructions) instead of the
  // headline-style subject line used for a book or file name.
  void useMessageBody() { messageBody = true; }

  void onEnter() override;
  void loop() override;
  void render(RenderLock&& lock) override;
};
