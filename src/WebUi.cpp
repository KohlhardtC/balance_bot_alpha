#include "WebUi.h"

#include <ESPAsyncWebServer.h>
#include <esp_timer.h>

#include "Messages.h"
#include "Recorder.h"
#include "RobotLog.h"
#include "StatusBox.h"
#include "config.h"

// The page, embedded at build time from src/web/index.html (platformio.ini).
extern const uint8_t indexHtmlStart[] asm("_binary_src_web_index_html_start");
extern const uint8_t indexHtmlEnd[] asm("_binary_src_web_index_html_end");

namespace {

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Fills the page's %VERSION% placeholder.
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

}  // namespace

namespace webui {

void begin() {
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
