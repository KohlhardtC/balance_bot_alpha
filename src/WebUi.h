// WebUi (docs/design.md): serves the page, the log at /log, status over a
// WebSocket at /ws, and the recording at /recording.
#pragma once

namespace webui {

// Starts the web server on port 80. Call after network::begin().
void begin();

}  // namespace webui
