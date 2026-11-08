#include "EyeDisplay.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1351.h>

#include "EyeAnimator.h"
#include "EyeIrisBitmap.h"
#include "RobotNetwork.h"
#include "StatusBox.h"
#include "StatusIcons.h"
#include "config.h"

namespace {

constexpr uint16_t kBlack = 0x0000;
constexpr uint16_t kWhite = 0xFFFF;
constexpr uint16_t kRed = 0xF800;
constexpr uint16_t kYellow = 0xFFE0;
constexpr uint16_t kIrisBlue = 0x64B8;  // RGB(100,150,200) — blends with the iris

constexpr int kIconSize = 16;
constexpr int kIconY = 0;
constexpr int kIcon1X = cfg::kOledWidth - kIconSize;       // battery (rightmost)
constexpr int kIcon2X = cfg::kOledWidth - kIconSize * 2 + 2; // WiFi (nudged right to even visual gaps)
constexpr int kIcon3X = cfg::kOledWidth - kIconSize * 3;   // health
constexpr int kIrisOffsetY = 10;

SPIClass oledSpi(HSPI);
Adafruit_SSD1351 display(cfg::kOledWidth, cfg::kOledHeight, &oledSpi,
                         cfg::kPinOledCs, cfg::kPinOledDc, cfg::kPinOledRst);
GFXcanvas16 canvas(cfg::kOledWidth, cfg::kOledHeight);

EyeAnimator animator({
    .blink_min_ms = cfg::kEyeBlinkMinMs,
    .blink_max_ms = cfg::kEyeBlinkMaxMs,
    .frame_interval_ms = cfg::kEyeFrameIntervalMs,
    .ip_display_ms = cfg::kEyeIpDisplayMs,
    .battery_full_v = cfg::kBatteryIconFullV,
    .battery_low_v = cfg::kBatteryIconLowV,
    .battery_warning_v = cfg::kBatteryWarningV,
    .gaze_min_ms = cfg::kGazeMinIntervalMs,
    .gaze_max_ms = cfg::kGazeMaxIntervalMs,
    .gaze_max_pixels = cfg::kGazeMaxPixels,
    .gaze_transit_ms = cfg::kGazeTransitMs,
    .gaze_hold_ms = cfg::kGazeHoldMs,
});

IPAddress startupIp;

uint16_t batteryColor(BatteryIcon icon) {
  switch (icon) {
    case BatteryIcon::kFull: return kIrisBlue;
    case BatteryIcon::kMid: return kWhite;
    case BatteryIcon::kLow: return kYellow;
    case BatteryIcon::kCritical: return kRed;
  }
  return kWhite;
}

void drawIris(int8_t dx, int8_t dy) {
  uint16_t* buf = canvas.getBuffer();
  memset(buf, 0, cfg::kOledWidth * cfg::kOledHeight * sizeof(uint16_t));
  int offy = kIrisOffsetY + dy;
  for (int row = 0; row < cfg::kOledHeight; ++row) {
    int src_row = row - offy;
    if (src_row < 0 || src_row >= cfg::kOledHeight) continue;
    for (int col = 0; col < cfg::kOledWidth; ++col) {
      int src_col = col - dx;
      if (src_col < 0 || src_col >= cfg::kOledWidth) continue;
      buf[row * cfg::kOledWidth + col] =
          kEyeIrisPixels[src_row * cfg::kOledWidth + src_col];
    }
  }
}

void drawEyelid(float fraction) {
  if (fraction <= 0.0f) return;
  int h = static_cast<int>(fraction * (cfg::kOledHeight / 2));
  if (h > cfg::kOledHeight / 2) h = cfg::kOledHeight / 2;
  canvas.fillRect(0, 0, cfg::kOledWidth, h, kBlack);
  canvas.fillRect(0, cfg::kOledHeight - h, cfg::kOledWidth, h, kBlack);
}

void drawIcons(const EyeFrame& f) {
  canvas.fillRect(kIcon3X, kIconY, cfg::kOledWidth - kIcon3X, kIconSize, kBlack);
  canvas.drawBitmap(kIcon1X, kIconY, kIconBattery, kIconSize, kIconSize,
                    batteryColor(f.battery));
  canvas.drawBitmap(kIcon2X, kIconY, kIconWifi, kIconSize, kIconSize,
                    f.wifi ? kIrisBlue : kRed);
  canvas.drawBitmap(kIcon3X, kIconY, f.healthy ? kIconHealthOk : kIconHealthWarn,
                    kIconSize, kIconSize, f.healthy ? kIrisBlue : kRed);
}

void drawIpAddress() {
  canvas.setTextColor(kWhite);
  canvas.setTextSize(1);
  String ip = startupIp.toString();
  int16_t x1, y1;
  uint16_t w, h;
  canvas.getTextBounds(ip.c_str(), 0, 0, &x1, &y1, &w, &h);
  int x = (cfg::kOledWidth - w) / 2;
  int y = cfg::kOledHeight - h - 4;
  canvas.fillRect(x - 2, y - 2, w + 4, h + 4, kBlack);
  canvas.setCursor(x, y);
  canvas.print(ip);
}

void pushFrame() {
  display.drawRGBBitmap(0, 0, canvas.getBuffer(), cfg::kOledWidth, cfg::kOledHeight);
}

void drawTask(void*) {
  animator.begin(millis());
  for (;;) {
    Status s = StatusBox::latest();
    bool wifi = network::wifiConnected();
    EyeFrame f = animator.frame(millis(), s, wifi);

    drawIris(f.iris_dx, f.iris_dy);
    drawEyelid(f.eyelid);
    drawIcons(f);
    if (f.show_ip) drawIpAddress();
    pushFrame();

    vTaskDelay(pdMS_TO_TICKS(cfg::kEyeFrameIntervalMs));
  }
}

}  // namespace

namespace eyedisplay {

void begin(IPAddress ip) {
  startupIp = ip;
  oledSpi.begin(cfg::kPinOledSck, -1, cfg::kPinOledMosi, cfg::kPinOledCs);
  display.begin(cfg::kOledSpiHz);
  display.setRotation(cfg::kOledRotation);
  display.fillScreen(kBlack);
  xTaskCreatePinnedToCore(drawTask, "eye", 4096, nullptr, 0, nullptr, 0);
}

}  // namespace eyedisplay
