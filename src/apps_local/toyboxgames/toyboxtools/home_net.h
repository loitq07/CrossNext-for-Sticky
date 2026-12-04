// CrossNext Wi-Fi bridge for Toybox tools (Kitchen Recipes, Decision Picker).
//
// Reads saved Wi-Fi networks from CrossNext's WifiCredentialStore instead of
// NVS, and handles BLE coexistence + Developer Mode handoff safely so starting
// either STA or SoftAP does not fail with "could not start Wi-Fi".
#pragma once

#include <Arduino.h>
#include <BlePageTurner.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <optional>
#include <string>

#include "CrossPointSettings.h"
#include "DevMode.h"
#include "Preferences.h"
#include "WifiCredentialStore.h"

namespace homenet {

inline constexpr size_t SSID_MAX = 33, PASS_MAX = 64;
inline constexpr uint32_t JOIN_MS = 15000;

inline char g_joined[SSID_MAX] = {};
inline bool g_ownedSta = false;
inline bool g_pausedDevMode = false;

enum class Result : uint8_t {
  Ok,
  NoWifiSaved,
  NotFound,
  Refused,
  Airplane,
};

inline void loadStore() { WIFI_STORE.loadFromFile(); }

inline bool haveWifi(Preferences&) {
  loadStore();
  return WIFI_STORE.getCredentialCount() > 0;
}

inline bool airplane(Preferences& p) { return p.getBool("air", false); }

inline bool canJoin(Preferences& p) {
  if (airplane(p)) return false;
  if (WiFi.status() == WL_CONNECTED) return true;
  return haveWifi(p);
}

inline std::optional<WifiCredential> primaryCredential() {
  loadStore();
  const std::string lastSsid = WIFI_STORE.getLastConnectedSsid();
  if (!lastSsid.empty()) {
    if (auto cred = WIFI_STORE.findCredential(lastSsid)) return cred;
  }
  if (WIFI_STORE.getCredentialCount() > 0) return WIFI_STORE.getCredentialAt(0);
  return std::nullopt;
}

inline void wifiName(Preferences&, char* out, size_t n, int slot = 0) {
  out[0] = 0;
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(out, n, "%s", WiFi.SSID().c_str());
    if (out[0]) return;
  }
  if (slot == 0) {
    if (auto cred = primaryCredential()) {
      snprintf(out, n, "%s", cred->ssid.c_str());
      return;
    }
  }
  loadStore();
  if (slot >= 0 && static_cast<size_t>(slot) < WIFI_STORE.getCredentialCount()) {
    if (auto cred = WIFI_STORE.getCredentialAt(static_cast<size_t>(slot))) {
      snprintf(out, n, "%s", cred->ssid.c_str());
    }
  }
}

inline void prepareRadioForWifi() {
  if (SETTINGS.ble.enabled) {
    SETTINGS.ble.enabled = 0;
    bleturner::switchOff();
    SETTINGS.saveToFile();
  }
  if (!g_pausedDevMode) {
    devmode::pause();
    g_pausedDevMode = true;
  }
}

inline void resumeDevMode() {
  if (g_pausedDevMode) {
    g_pausedDevMode = false;
    devmode::resume();
  }
}

inline Result joinCredential(const WifiCredential& cred, uint32_t timeoutMs = JOIN_MS) {
  WiFi.persistent(false);
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);

  uint8_t mac[6] = {};
  if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK) {
    char hostname[sizeof("CrossNext-") + 12];
    snprintf(hostname, sizeof(hostname), "CrossNext-%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3],
             mac[4], mac[5]);
    WiFi.setHostname(hostname);
  }

  WiFi.begin(cred.ssid.c_str(), cred.password.empty() ? nullptr : cred.password.c_str());
  const uint32_t t0 = millis();
  wl_status_t st = WiFi.status();
  while (st != WL_CONNECTED && millis() - t0 < timeoutMs) {
    if (st == WL_CONNECT_FAILED) break;
    delay(100);
    st = WiFi.status();
  }
  if (st == WL_CONNECTED) {
    snprintf(g_joined, sizeof(g_joined), "%s", cred.ssid.c_str());
    g_ownedSta = true;
    return Result::Ok;
  }
  const Result r = (st == WL_NO_SSID_AVAIL) ? Result::NotFound : Result::Refused;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  g_ownedSta = false;
  return r;
}

inline Result connect(Preferences& p) {
  if (airplane(p)) return Result::Airplane;

  g_joined[0] = 0;
  if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
    prepareRadioForWifi();
    snprintf(g_joined, sizeof(g_joined), "%s", WiFi.SSID().c_str());
    g_ownedSta = false;
    return Result::Ok;
  }

  loadStore();
  if (WIFI_STORE.getCredentialCount() == 0) return Result::NoWifiSaved;

  prepareRadioForWifi();

  std::string tried;
  Result r = Result::NotFound;
  if (auto primary = primaryCredential()) {
    tried = primary->ssid;
    r = joinCredential(*primary);
    if (r == Result::Ok) return r;
  }
  const size_t count = WIFI_STORE.getCredentialCount();
  for (size_t i = 0; i < count; i++) {
    auto cred = WIFI_STORE.getCredentialAt(i);
    if (!cred.has_value() || cred->ssid.empty() || cred->ssid == tried) continue;
    r = joinCredential(*cred);
    if (r == Result::Ok) return r;
  }
  resumeDevMode();
  return r;
}

inline void off() {
  if (g_ownedSta) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    g_ownedSta = false;
  }
  resumeDevMode();
}

}  // namespace homenet
