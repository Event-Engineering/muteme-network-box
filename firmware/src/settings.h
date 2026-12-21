// Settings saved in flash. Safe from any task.
#pragma once

#include <string>

#include <cstdint>

#include "box_config.h"
#include "esp_err.h"
#include "network_config.h"

namespace settings {

// Read them from flash. Call once, after NVS is ready.
void load();

// IP address or host name. Empty if not set.
std::string companionHost();
esp_err_t setCompanionHost(const std::string &host);

// The box's own address. Takes effect at the next restart.
NetworkConfig network();
esp_err_t setNetwork(const NetworkConfig &config);
// Name and offline look. Take effect at once, apart from the network host name.
BoxConfig box();
esp_err_t setBox(const BoxConfig &config);

// Goes up whenever a setting changes, so a task can tell when to read them again.
uint32_t generation();

// Back to DHCP. Keeps the Companion address.
esp_err_t resetNetwork();
// Every setting back to how a new box has it. Restart afterwards: the ones in use are not changed.
esp_err_t resetAll();

} // namespace settings
