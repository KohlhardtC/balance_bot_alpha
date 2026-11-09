// Network (docs/design.md): joins known WiFi or starts the hotspot, answers
// to balancebot.local, and installs firmware sent over WiFi. Named
// RobotNetwork because Arduino core 3 has its own Network.h.
#pragma once

#include <IPAddress.h>

namespace network {

// Joins WiFi, or starts the hotspot after kWifiJoinTimeoutMs, then starts
// mDNS and updates. Blocks while joining WiFi, and carries on if the hotspot
// fails. Call before webui::begin().
void begin();

// The robot's address: on home WiFi, or 192.168.4.1 on its hotspot.
IPAddress ipAddress();

// True when joined to a known WiFi network (not on its own hotspot).
bool wifiConnected();

// Live signal strength in dBm, or 0 when on the hotspot / disconnected.
int8_t wifiRssi();

}  // namespace network
