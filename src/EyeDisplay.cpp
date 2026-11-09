#include "EyeDisplay.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1351.h>
#include <miniz.h>

#include <math.h>

#include "EyeAnimator.h"
#include "EyeAssets.h"
#include "IrisPolarTexture.h"
#include "RobotNetwork.h"
#include "StatusBox.h"
#include "StatusIcons.h"
#include "config.h"

namespace {

constexpr uint16_t kBlack = 0x0000;
constexpr uint16_t kWhite = 0xFFFF;
constexpr uint16_t kRed = 0xF800;
constexpr uint16_t kYellow = 0xFFE0;
constexpr uint16_t kIrisBlue = 0x64B8;

constexpr int kIconSize = 16;
constexpr int kIconY = 0;
constexpr int kIcon1X = cfg::kOledWidth - kIconSize;
constexpr int kIcon2X = cfg::kOledWidth - kIconSize * 2 + 2;
constexpr int kIcon3X = cfg::kOledWidth - kIconSize * 3;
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
    .wifi_rssi_strong = cfg::kWifiRssiStrong,
    .wifi_rssi_weak = cfg::kWifiRssiWeak,
});

IPAddress startupIp;
uint16_t* sclera_buf = nullptr;
uint8_t* upper_lid = nullptr;
uint8_t* lower_lid = nullptr;

constexpr float kCenterX = cfg::kOledWidth / 2.0f;
constexpr float kCenterY = cfg::kOledHeight / 2.0f;
constexpr float kIrisCenterY = kCenterY + kIrisOffsetY;
constexpr int kPupilR2 = kPupilRadius * kPupilRadius;
constexpr int kIrisR2 = kIrisRadius * kIrisRadius;
constexpr float kAngleScale = kAngleSteps / (2.0f * 3.14159265f);
constexpr int kScleraHalf = cfg::kScleraSize / 2;

constexpr int kInflateFlags =
    TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF;

// tinfl_decompress_mem_to_mem puts an 11 KB tinfl_decompressor on the
// stack, which overflows the 8 KB Arduino setup task.  Heap-allocate it.
bool inflate(void* dst, size_t dst_len, const void* src, size_t src_len) {
  auto* d = static_cast<tinfl_decompressor*>(malloc(sizeof(tinfl_decompressor)));
  if (!d) return false;
  tinfl_init(d);
  tinfl_status st = tinfl_decompress(
      d, static_cast<const mz_uint8*>(src), &src_len,
      static_cast<mz_uint8*>(dst), static_cast<mz_uint8*>(dst), &dst_len,
      kInflateFlags);
  free(d);
  return st == TINFL_STATUS_DONE;
}

void decompressAssets() {
  sclera_buf = static_cast<uint16_t*>(
      ps_malloc(cfg::kScleraSize * cfg::kScleraSize * sizeof(uint16_t)));
  if (!sclera_buf) return;
  inflate(sclera_buf, kScleraRawSize, kScleraCompressed,
          kScleraCompressedSize);

  upper_lid = static_cast<uint8_t*>(
      ps_malloc(cfg::kOledWidth * cfg::kOledHeight));
  if (!upper_lid) return;
  inflate(upper_lid, kUpperLidRawSize, kUpperLidCompressed,
          kUpperLidCompressedSize);

  lower_lid = static_cast<uint8_t*>(
      ps_malloc(cfg::kOledWidth * cfg::kOledHeight));
  if (!lower_lid) return;
  inflate(lower_lid, kLowerLidRawSize, kLowerLidCompressed,
          kLowerLidCompressedSize);
}

void drawEye(int8_t gaze_dx, int8_t gaze_dy, float eyelid) {
  uint16_t* buf = canvas.getBuffer();

  float iris_cx = kCenterX + gaze_dx;
  float iris_cy = kIrisCenterY + gaze_dy;

  int pan_x = static_cast<int>(gaze_dx * cfg::kGazePanScale);
  int pan_y = static_cast<int>(gaze_dy * cfg::kGazePanScale);

  int uT = cfg::kUpperLidOpen +
           static_cast<int>(eyelid * (255 - cfg::kUpperLidOpen));
  int lT = cfg::kLowerLidOpen +
           static_cast<int>(eyelid * (255 - cfg::kLowerLidOpen));
  uT += static_cast<int>(gaze_dy * cfg::kLidGazeTrack);
  if (uT < 0) uT = 0;
  if (uT > 255) uT = 255;
  if (lT > 255) lT = 255;

  for (int row = 0; row < cfg::kOledHeight; ++row) {
    for (int col = 0; col < cfg::kOledWidth; ++col) {
      int idx = row * cfg::kOledWidth + col;

      if (upper_lid[idx] <= uT || lower_lid[idx] <= lT) {
        buf[idx] = kBlack;
        continue;
      }

      if (row < kIconSize && col >= kIcon3X) {
        buf[idx] = kBlack;
        continue;
      }

      float fx = col - iris_cx;
      float fy = row - iris_cy;
      float dist2 = fx * fx + fy * fy;

      if (dist2 < kPupilR2) {
        buf[idx] = kBlack;
      } else {
        float dist = sqrtf(dist2);
        int d = static_cast<int>(dist) - kPupilRadius;
        if (d >= 0 && d < kIrisRingWidth) {
          float angle = atan2f(fy, fx);
          if (angle < 0.0f) angle += 2.0f * 3.14159265f;
          int a = static_cast<int>(angle * kAngleScale) % kAngleSteps;
          buf[idx] = pgm_read_word(&kIrisPolar[d][a]);
        } else {
          int sx = col - static_cast<int>(kCenterX) + kScleraHalf - pan_x;
          int sy = row - static_cast<int>(kIrisCenterY) + kScleraHalf - pan_y;
          if (sx < 0) sx = 0;
          if (sx >= cfg::kScleraSize) sx = cfg::kScleraSize - 1;
          if (sy < 0) sy = 0;
          if (sy >= cfg::kScleraSize) sy = cfg::kScleraSize - 1;
          buf[idx] = sclera_buf[sy * cfg::kScleraSize + sx];
        }
      }
    }
  }
}

uint16_t batteryColor(BatteryIcon icon) {
  switch (icon) {
    case BatteryIcon::kFull: return kIrisBlue;
    case BatteryIcon::kMid: return kIrisBlue;
    case BatteryIcon::kLow: return kRed;
    case BatteryIcon::kCritical: return kRed;
  }
  return kIrisBlue;
}

const uint8_t* batteryBitmap(BatteryIcon icon) {
  switch (icon) {
    case BatteryIcon::kFull: return kIconBattery3;
    case BatteryIcon::kMid: return kIconBattery2;
    case BatteryIcon::kLow: return kIconBattery1;
    case BatteryIcon::kCritical: return kIconBattery1;
  }
  return kIconBattery3;
}

const uint8_t* wifiBitmap(WifiSignal sig) {
  switch (sig) {
    case WifiSignal::kStrong: return kIconWifi3;
    case WifiSignal::kGood: return kIconWifi2;
    case WifiSignal::kWeak: return kIconWifi1;
    case WifiSignal::kNone: return kIconWifi3;
  }
  return kIconWifi3;
}

void drawIcons(const EyeFrame& f) {
  canvas.fillRect(kIcon3X, kIconY, cfg::kOledWidth - kIcon3X, kIconSize, kBlack);
  canvas.drawBitmap(kIcon1X, kIconY, batteryBitmap(f.battery), kIconSize, kIconSize,
                    batteryColor(f.battery));
  canvas.drawBitmap(kIcon2X, kIconY, wifiBitmap(f.wifi), kIconSize, kIconSize,
                    f.wifi == WifiSignal::kNone ? kRed : kIrisBlue);
  if (!f.healthy)
    canvas.drawBitmap(kIcon3X, kIconY, kIconHealthWarn, kIconSize, kIconSize, kRed);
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
  display.drawRGBBitmap(0, 0, canvas.getBuffer(), cfg::kOledWidth,
                        cfg::kOledHeight);
}

void drawTask(void*) {
  animator.begin(millis());
  for (;;) {
    Status s = StatusBox::latest();
    int8_t rssi = network::wifiRssi();
    EyeFrame f = animator.frame(millis(), s, rssi);

    drawEye(f.iris_dx, f.iris_dy, f.eyelid);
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
  decompressAssets();
  oledSpi.begin(cfg::kPinOledSck, -1, cfg::kPinOledMosi, cfg::kPinOledCs);
  display.begin(cfg::kOledSpiHz);
  display.setRotation(cfg::kOledRotation);
  display.fillScreen(kBlack);
  xTaskCreatePinnedToCore(drawTask, "eye", 4096, nullptr, 0, nullptr, 0);
}

}  // namespace eyedisplay
