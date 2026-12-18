// The MuteMe on the USB-C port, with the S3 as USB host. Call everything from one task.
#pragma once

#include <cstddef>
#include <cstdint>

#include "esp_err.h"

namespace muteme_usb {

struct Event {
	enum class Type { Attached, Detached, Report } type;
	uint8_t data[64];
	size_t length;
};

// Takes the USB port over from the COM port. After this, flashing over USB needs BOOT and RESET.
esp_err_t start();

// Wait for the next event. Returns false if there was none in the time.
bool next(Event &event, uint32_t timeoutMs);

// The MuteMe in use, or 0.
uint16_t productId();

// The bits are in muteme.h.
esp_err_t setLed(uint8_t led);

} // namespace muteme_usb
