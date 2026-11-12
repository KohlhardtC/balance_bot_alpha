#include "RobotNetwork.h"

#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WiFiMulti.h>

#include "Events.h"
#include "RobotLog.h"
#include "StatusBox.h"
#include "config.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy include/secrets.example.h to include/secrets.h and fill in your WiFi details"
#endif

namespace {

WiFiMulti wifiMulti;
bool joinedKnownNetwork = false;

// ArduinoOTA has to be polled. Pinned to core 0, away from balancing
// (docs/design.md, Timing).
void updateTask(void*) {
  for (;;) {
    Mode m = StatusBox::latest().mode;
    if (m == Mode::kResting || m == Mode::kFault) ArduinoOTA.handle();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Tries the known networks until one answers or the timeout passes.
bool joinKnownWifi() {
  for (const auto& net : secrets::kWifiNetworks) wifiMulti.addAP(net.ssid, net.password);
  const uint32_t start = millis();
  while (millis() - start < cfg::kWifiJoinTimeoutMs) {
    if (wifiMulti.run() == WL_CONNECTED) return true;
  }
  return false;
}

}  // namespace

namespace network {

void begin() {
  WiFi.persistent(false);  // never save credentials to flash (docs/design.md, Timing)
  WiFi.setHostname(cfg::kHostname);
  WiFi.mode(WIFI_STA);
  joinedKnownNetwork = joinKnownWifi();
  if (joinedKnownNetwork) {
    robotlog::print("Joined %s, at %s", WiFi.SSID().c_str(), ipAddress().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP);
    if (WiFi.softAP(cfg::kHotspotSsid, secrets::kHotspotPassword)) {
      robotlog::print("Started hotspot %s, at %s", cfg::kHotspotSsid,
                      ipAddress().toString().c_str());
    } else {
      robotlog::print("Hotspot failed to start: is kHotspotPassword at least 8 characters?");
    }
  }

  ArduinoOTA.setHostname(cfg::kHostname);
  ArduinoOTA.setPassword(secrets::kOtaPassword);
  ArduinoOTA.onStart([]() { Events::raise(kUpdateStarting); });
  ArduinoOTA.onError([](ota_error_t) { Events::raise(kUpdateFailed); });
  ArduinoOTA.begin();
  MDNS.addService("http", "tcp", 80);
  xTaskCreatePinnedToCore(updateTask, "update", 4096, nullptr, 1, nullptr, 0);
}

IPAddress ipAddress() { return joinedKnownNetwork ? WiFi.localIP() : WiFi.softAPIP(); }

bool wifiConnected() { return joinedKnownNetwork; }

int8_t wifiRssi() {
  if (!joinedKnownNetwork || WiFi.status() != WL_CONNECTED) return 0;
  return static_cast<int8_t>(WiFi.RSSI());
}

}  // namespace network
