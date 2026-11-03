// Copy this file to include/secrets.h, which git ignores, and fill it in.
// Never commit secrets.h (docs/design.md, choice 8).
#pragma once

namespace secrets {

struct WifiNetwork {
  const char* ssid;
  const char* password;
};

// Networks the robot tries at start, strongest first. The ESP32-S3 is
// 2.4 GHz only; an iPhone hotspot needs "Maximize Compatibility" on.
constexpr WifiNetwork kWifiNetworks[] = {
    {"home-network-name", "home-network-password"},
    {"phone-hotspot-name", "phone-hotspot-password"},
};

// The robot's own hotspot, used when none of the networks above answers.
// At least 8 characters, or the hotspot won't start.
constexpr const char* kHotspotPassword = "choose-a-password";

// Firmware updates over WiFi. Put the same value in the laptop's
// BALANCEBOT_OTA_PASSWORD environment variable, which feather_ota uses.
constexpr const char* kOtaPassword = "choose-another-password";

}  // namespace secrets
