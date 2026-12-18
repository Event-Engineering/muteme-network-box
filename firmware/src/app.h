// Ties the MuteMe to Companion.
#pragma once

#include <string>

#include "esp_err.h"

namespace app {

esp_err_t start();

// For the web page: lines of "key<tab>value". Safe from any task.
std::string status();
// Flash the MuteMe and the status light for a while.
void identify();

} // namespace app
