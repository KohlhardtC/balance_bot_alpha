# Knobs

Every named constant, enum value, `#if` and build flag in the firmware, and why it's there. `tools/check.py` fails if the code has one that isn't listed here, or this list has one the code no longer has. Adding a knob needs Chris's OK (kit rule 7); the commit that adds it adds its line here, so it shows up in review. Delete a line when its knob goes.

| Name | What it is, and where it was approved |
|---|---|
| `kFirmwareVersion` | Shown on the page; bumped to check updates over WiFi (slice 1) |
| `kHostname` | `balancebot`, the name in `balancebot.local` (slice 1 plan) |
| `kHotspotSsid` | `BalanceBot`, the fallback hotspot's name (slice 1 plan) |
| `kWifiJoinTimeoutMs` | 15 s of trying known WiFi before the hotspot starts (slice 1 plan) |
| `kPinDriverEnable` | GPIO 11, both drivers' enable pin (`docs/facts.md`) |
| `kWheelDiameterM` | 100 mm, measured (`docs/facts.md`) |
| `kMicrosteps` | 8 (design, Parameters) |
| `kPi` | Used by `Units`; a fixed fact, not a setting |
| `kFullStepsPerRev` | 200, the motors' full steps per turn; a fixed fact, not a setting |
| `CONFIG_ASYNC_TCP_RUNNING_CORE` | Keeps the web server's network task on core 0 (design, Timing) |
| `#if __has_include("secrets.h")` | Stops the build with a clear message when `secrets.h` is missing (design, choice 8) |
