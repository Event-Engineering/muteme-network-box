// The board's RGB LED, which shows through the case as STATUS.
#pragma once

#include "esp_err.h"

namespace status_light {

enum class Status {
	Starting,  // white
	Fault,     // red, flashing
	NoLink,    // red: no Ethernet cable
	NoAddress, // amber: cable in, waiting for an address
	Online,    // blue: on the network, not yet talking to Companion
	Connected, // green: Companion has accepted the surface
};

// Also runs a red, green, blue lamp test.
esp_err_t start();

// Safe from any task. A fault stays showing until restart.
void show(Status status);

// Flash white for a while, to find the box.
void identify(uint32_t forMs);

const char *name(Status status);
Status current();

} // namespace status_light
