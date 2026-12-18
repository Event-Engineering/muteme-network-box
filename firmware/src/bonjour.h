// Bonjour (mDNS): the box's .local name, and announcing it so Companion's Discover list can set it up.
#pragma once

#include <string>

#include "esp_err.h"

namespace bonjour {

// Call once the network interface exists.
esp_err_t start();

// The box's name changed: announce the new one. Safe from any task.
void update();

// Companions announcing their Satellite port, for the page. Starts looking if it isn't already and the last
// look is a few seconds old. Lines of "name<tab>address", after a first line of "searching" or "done".
std::string companions();

} // namespace bonjour
