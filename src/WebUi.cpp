#include "WebUi.h"

#include <ESPAsyncWebServer.h>
#include <esp_timer.h>

#include <memory>

#include "DriveBox.h"
#include "Events.h"
#include "GainsBox.h"
#include "Messages.h"
#include "Recorder.h"
#include "RobotLog.h"
#include "StatusBox.h"
#include "config.h"

extern const uint8_t indexHtmlStart[] asm("_binary_src_web_index_html_start");
extern const uint8_t indexHtmlEnd[] asm("_binary_src_web_index_html_end");

namespace {

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

String fillPlaceholder(const String& name) {
  return name == "VERSION" ? String(cfg::kFirmwareVersion) : String();
}

void broadcastStatus(void*) {
  if (!ws.count()) return;
  Status s = StatusBox::latest();
  char buf[cfg::kStatusBufBytes];
  size_t n = Messages::formatStatus(s, buf, sizeof(buf));
  ws.textAll(buf, n);
}

void onWsEvent(AsyncWebSocket*, AsyncWebSocketClient*, AwsEventType type, void*, uint8_t* data,
               size_t len) {
  if (type != WS_EVT_DATA) return;
  Messages::Command cmd = Messages::parseCommand(reinterpret_cast<const char*>(data), len);
  switch (cmd.type) {
    case Messages::Command::kStandUp: Events::raise(kStandUp); break;
    case Messages::Command::kStop: Events::raise(kStop); break;
    case Messages::Command::kDrive:
      DriveBox::put(cmd.drive);
      break;
    case Messages::Command::kGains:
      GainsBox::put(cmd.gains);
      Events::raise(kGainsChanged);
      break;
    default: break;
  }
}

}  // namespace

namespace webui {

void begin() {
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send(200, "text/html", indexHtmlStart, indexHtmlEnd - indexHtmlStart - 1,
                  fillPlaceholder);
  });
  server.on("/log", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send(200, "text/plain", robotlog::text());
  });
  server.on("/recording", HTTP_GET, [](AsyncWebServerRequest* request) {
    const int n = Recorder::snapshot();
    // Shared flag: the lambda releases normally; if the client disconnects
    // mid-download the shared_ptr destructor releases instead.
    auto released = std::shared_ptr<bool>(new bool(false), [](bool* p) {
      if (!*p) Recorder::snapshotRelease();
      delete p;
    });
    auto* response = request->beginChunkedResponse(
        "text/csv",
        [n, i = 0, released](uint8_t* buf, size_t maxLen, size_t) mutable -> size_t {
          if (i < 0) return 0;  // done
          size_t written = 0;
          if (i == 0) {
            const char hdr[] = "time_ms,tilt_deg,tilt_rate_dps,battery_v,accel,steer,"
                               "left_pos,right_pos,left_speed_mps,right_speed_mps,"
                               "left_rc,right_rc,left_running,right_running,"
                               "left_ot,left_otpw,left_cs,right_ot,right_otpw,right_cs,"
                               "target_speed_mps\n";
            size_t hlen = sizeof(hdr) - 1;
            if (hlen > maxLen) return RESPONSE_TRY_AGAIN;
            memcpy(buf, hdr, hlen);
            written = hlen;
          }
          while (i < n && written + 200 <= maxLen) {
            const Tick& t = Recorder::snapshotTick(i);
            int len = snprintf(reinterpret_cast<char*>(buf + written), 200,
                               "%.1f,%.2f,%.1f,%.2f,%.4f,%.4f,%ld,%ld,%.4f,%.4f,"
                               "%d,%d,%d,%d,%d,%d,%u,%d,%d,%u,%.4f\n",
                               t.time_us / 1000.0f, t.tilt, t.tilt_rate, t.battery_v, t.accel,
                               t.steer, (long)t.left_pos, (long)t.right_pos, t.left_speed,
                               t.right_speed, t.left_rc, t.right_rc, t.left_running,
                               t.right_running, t.left_ot, t.left_otpw, t.left_cs,
                               t.right_ot, t.right_otpw, t.right_cs, t.target_speed);
            written += len;
            ++i;
          }
          if (i >= n) {
            Recorder::snapshotRelease();
            *released = true;
            i = -1;
          }
          return written;
        });
    request->send(response);
  });
  server.begin();

  esp_timer_create_args_t timer = {};
  timer.callback = broadcastStatus;
  timer.name = "ws_status";
  esp_timer_handle_t handle;
  ESP_ERROR_CHECK(esp_timer_create(&timer, &handle));
  ESP_ERROR_CHECK(esp_timer_start_periodic(handle, cfg::kStatusBroadcastUs));
}

}  // namespace webui
