#include "WebUi.h"

#include <ESPAsyncWebServer.h>
#include <esp_timer.h>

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
    request->send(200, "text/csv", Recorder::download());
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
