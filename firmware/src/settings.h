// Settings saved in flash. Safe from any task.
#pragma once

#include <cstdint>
#include <string>

#include "esp_err.h"

namespace settings {

// Read them from flash. Call once, after NVS is ready.
void load();

// IP address or host name. Empty if not set.
std::string companionHost();
esp_err_t setCompanionHost(const std::string &host);

} // namespace settings
