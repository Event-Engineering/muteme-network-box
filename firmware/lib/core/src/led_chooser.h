// Decides what the MuteMe's LED shows: Companion's colour, the identify flash, or nothing when there is
// no connection, so it never shows a stale colour.
#pragma once

#include <cstdint>

#include "muteme.h"

class LedChooser {
public:
	// White for this long, then off for this long, as in the plugin.
	static constexpr uint32_t kFlashMs = 250;

	void setColour(muteme::Rgb colour) { led_ = muteme::colourToLed(colour); }
	void setIdentify(bool on, uint32_t nowMs) {
		if (on && !identify_) identifySinceMs_ = nowMs;
		identify_ = on;
	}
	// Companion sends the colour and the identify setting again when the surface comes back.
	void onDisconnected() {
		led_ = muteme::kLedOff;
		identify_ = false;
	}

	uint8_t at(uint32_t nowMs) const {
		if (!identify_) return led_;
		return (nowMs - identifySinceMs_) / kFlashMs % 2 == 0 ? muteme::kLedWhite : muteme::kLedOff;
	}

private:
	uint8_t led_ = muteme::kLedOff;
	bool identify_ = false;
	uint32_t identifySinceMs_ = 0;
};
