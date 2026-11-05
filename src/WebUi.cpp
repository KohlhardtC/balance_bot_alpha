#include "WebUi.h"

#include <ESPAsyncWebServer.h>

#include "RobotLog.h"
#include "config.h"

// The page, embedded at build time from src/web/index.html (platformio.ini).
extern const uint8_t indexHtmlStart[] asm("_binary_src_web_index_html_start");
extern const uint8_t indexHtmlEnd[] asm("_binary_src_web_index_html_end");

namespace {

AsyncWebServer server(80);

// Fills the page's %VERSION% placeholder.
String fillPlaceholder(const String& name) {
  return name == "VERSION" ? String(cfg::kFirmwareVersion) : String();
}

}  // namespace

namespace webui {

void begin() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    // The build adds a terminating zero to the embedded file; it isn't page.
    request->send(200, "text/html", indexHtmlStart, indexHtmlEnd - indexHtmlStart - 1,
                  fillPlaceholder);
  });
  server.on("/log", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send(200, "text/plain", robotlog::text());
  });
  server.begin();
}

}  // namespace webui
