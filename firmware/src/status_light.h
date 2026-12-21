// The board's RGB LED, which shows through the case as the status light.
#pragma once

#include "box_config.h"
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

// Over the network colours: off while the MuteMe is held (at least briefly, so a tap shows), and a slow
// blink while there is no MuteMe. Safe from any task.
void touched(bool pressed);
void setMuteMePresent(bool present);

// Flash white for a while, to find the box. Always at full brightness.
void identify(uint32_t forMs);

// Normal, dim or off. Safe from any task.
void setBrightness(Brightness brightness);

const char *name(Status status);
Status current();

} // namespace status_light
