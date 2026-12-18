// W5500 Ethernet: DHCP (self-assigned if nothing answers), or a static address. Drives the status light as the
// link and address come and go.
#pragma once

#include <string>

#include "esp_err.h"
#include "network_config.h"

namespace ethernet {

esp_err_t start(const NetworkConfig &config);

// Empty until there is one.
std::string address();
// For the page's status card. Fields are empty when unknown.
struct Details {
	std::string address, how, mask, gateway, hostName, mac, link;
};
Details details();

} // namespace ethernet
