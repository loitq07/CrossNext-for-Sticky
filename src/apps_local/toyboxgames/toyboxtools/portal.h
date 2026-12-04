// Phone pairing plumbing shared by Toybox tools (SoftAP captive portal +
// optional home-Wi-Fi mDNS mode).
#pragma once

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>

#include <functional>

#include "lan_web.h"

namespace portal {

class Portal {
 public:
  using Handler = std::function<void()>;

  ~Portal() { end(); }

  bool begin() {
    if (_running) return true;

    if (!_dns) _dns = new DNSServer();
    if (!_dns) return false;

    homenet::prepareRadioForWifi();

    WiFi.softAPmacAddress(mac_);
    snprintf(_ssid, sizeof(_ssid), "TOYBOX-%02X%02X", mac_[4], mac_[5]);
    for (int i = 0; i < 8; i++) _pass[i] = '0' + static_cast<char>(esp_random() % 10);
    _pass[8] = 0;

    WiFi.persistent(false);
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true, true);
    WiFi.mode(WIFI_OFF);
    delay(150);
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(_ssid, _pass)) {
      WiFi.mode(WIFI_OFF);
      delay(400);
      WiFi.mode(WIFI_AP);
      delay(100);
      if (!WiFi.softAP(_ssid, _pass)) {
        delete _dns;
        _dns = nullptr;
        homenet::resumeDevMode();
        return false;
      }
    }
    delay(200);
    _ip = WiFi.softAPIP();

    _dns->setErrorReplyCode(DNSReplyCode::NoError);
    _dns->start(53, "*", _ip);
    _server.begin();
    _running = true;
    return true;
  }

  bool beginHome(Preferences& p, const char* path) {
    if (_running) end();
    if (!lanweb::join(p)) return false;
    _server.begin();
    _home = _running = true;
    snprintf(_homeUrl, sizeof(_homeUrl), "http://toybox.local%s", path);
    lanweb::ipUrl(path, _ipUrl, sizeof(_ipUrl));
    return true;
  }

  bool home() const { return _home; }
  const char* homeUrl() const { return _homeUrl; }
  const char* ipUrl() const { return _ipUrl; }

  void end() {
    if (_home) {
      _server.stop();
      lanweb::leave();
      _home = _running = false;
      return;
    }
    if (!_running) {
      delete _dns;
      _dns = nullptr;
      homenet::resumeDevMode();
      return;
    }
    _server.stop();
    if (_dns) {
      _dns->stop();
      delete _dns;
      _dns = nullptr;
    }
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    _running = false;
    homenet::resumeDevMode();
  }

  bool hasClient() const { return _running && !_home && WiFi.softAPgetStationNum() > 0; }

  void loop() {
    if (_running && _home) {
      _server.handleClient();
      return;
    }
    if (!_running || !_dns) return;
    _dns->processNextRequest();
    _server.handleClient();
  }

  void serveIndex(Handler h) {
    _server.on("/", HTTP_GET, h);
    _server.on("/hotspot-detect.html", HTTP_GET, h);
    _server.on("/generate_204", HTTP_GET, h);
    _server.on("/gen_204", HTTP_GET, h);
    _server.on("/ncsi.txt", HTTP_GET, h);
    _server.on("/connecttest.txt", HTTP_GET, h);
    _server.onNotFound(h);
  }
  void on(const char* path, HTTPMethod method, Handler h) { _server.on(path, method, h); }

  WebServer& server() { return _server; }
  bool running() const { return _running; }
  const char* ssid() const { return _ssid; }
  const char* password() const { return _pass; }
  const char* url() const { return _url; }
  String wifiPayload() const { return String("WIFI:T:WPA;S:") + _ssid + ";P:" + _pass + ";;"; }

 private:
  WebServer _server{80};
  DNSServer* _dns = nullptr;
  IPAddress _ip;
  uint8_t mac_[6] = {};
  bool _running = false;
  char _ssid[20] = {}, _pass[12] = {};
  char _url[24] = "http://192.168.4.1";
  bool _home = false;
  char _homeUrl[40] = {}, _ipUrl[40] = {};
};

}  // namespace portal
