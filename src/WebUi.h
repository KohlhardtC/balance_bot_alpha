// WebUi (docs/design.md): serves the page. Slice 1 serves a placeholder
// showing the firmware version; status and commands come in later slices.
#pragma once

namespace webui {

// Starts the web server on port 80. Call after network::begin().
void begin();

}  // namespace webui
