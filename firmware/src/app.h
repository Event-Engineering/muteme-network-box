// Ties the MuteMe to Companion.
#pragma once

#include <string>

#include "esp_err.h"

namespace app {

esp_err_t start();

// For the web page. Safe from any task.
std::string status();

} // namespace app
