// W5500 Ethernet: DHCP with a fallback address, or a static address. Drives the status light as the
// link and address come and go.
#pragma once

#include <string>

#include "esp_err.h"
#include "network_config.h"

namespace ethernet {

esp_err_t start(const NetworkConfig &config);

// Empty until there is one.
std::string address();
// The address and how it was got, for the page.
std::string describe();

// While Companion is connected or the page is in use, the fallback address is not dropped to look for DHCP.
void setCompanionConnected(bool connected);
void notePageUse();

} // namespace ethernet
