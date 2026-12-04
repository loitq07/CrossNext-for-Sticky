// Phone pages on the home Wi-Fi: join the saved CrossNext Wi-Fi network and
// expose toybox.local while active.
#pragma once

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "Preferences.h"
#include "home_net.h"

namespace lanweb {

inline bool join(Preferences& p) {
  if (homenet::connect(p) != homenet::Result::Ok) return false;
  MDNS.end();
  MDNS.begin("toybox");
  MDNS.addService("http", "tcp", 80);
  return true;
}

inline void leave() {
  MDNS.end();
  homenet::off();
}

inline void ipUrl(const char* path, char* out, size_t n) {
  snprintf(out, n, "http://%s%s", WiFi.localIP().toString().c_str(), path);
}

}  // namespace lanweb
