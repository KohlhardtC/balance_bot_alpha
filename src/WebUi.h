// WebUi (docs/design.md): serves the page and the log at /log. The page is a
// placeholder showing the firmware version; status and commands come in later
// slices.
#pragma once

namespace webui {

// Starts the web server on port 80. Call after network::begin().
void begin();

}  // namespace webui
