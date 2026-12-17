// W5500 Ethernet with DHCP. Drives the status light as the link and address come and go.
#pragma once

#include <string>

#include "esp_err.h"

namespace ethernet {

esp_err_t start();

// Empty until there is one.
std::string address();

} // namespace ethernet
