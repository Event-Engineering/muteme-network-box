// Decides what the MuteMe's LED shows: Companion's colour, the identify flash, or the chosen look for when
// Companion doesn't have the surface.
#pragma once

#include <cstdint>

#include "box_config.h"
#include "muteme.h"

class LedChooser {
public:
	// Identify: white for this long, then off for this long, as in the plugin.
	static constexpr uint32_t kFlashMs = 250;
	// The "flash" look when Companion is unreachable.
	static constexpr uint32_t kOfflineFlashMs = 1000;

	void setColour(muteme::Rgb colour) { led_ = muteme::colourToLed(colour); }
	// The tick box in Companion.
	void setIdentify(bool on) { identify_ = on; }
	// The button on the page.
	void identifyUntil(uint32_t untilMs) {
		pageIdentify_ = true;
		pageUntilMs_ = untilMs;
	}
	void setOfflineLook(OfflineLook look, uint8_t led) {
		look_ = look;
		offlineLed_ = led;
	}
	// Companion has the surface. When it goes, its colour and identify go too: it sends them again.
	void setConnected(bool connected) {
		connected_ = connected;
		if (connected) return;
		led_ = muteme::kLedOff;
		identify_ = false;
	}

	uint8_t at(uint32_t nowMs) {
		if (pageIdentify_ && static_cast<int32_t>(pageUntilMs_ - nowMs) <= 0) pageIdentify_ = false;
		if (identify_ || pageIdentify_) return nowMs / kFlashMs % 2 == 0 ? muteme::kLedWhite : muteme::kLedOff;
		if (connected_) return led_;
		switch (look_) {
		case OfflineLook::Steady:
			return offlineLed_;
		case OfflineLook::Flash:
			return nowMs / kOfflineFlashMs % 2 == 0 ? offlineLed_ : muteme::kLedOff;
		default:
			return muteme::kLedOff;
		}
	}

private:
	uint8_t led_ = muteme::kLedOff;
	bool connected_ = false;
	bool identify_ = false;
	bool pageIdentify_ = false;
	uint32_t pageUntilMs_ = 0;
	OfflineLook look_ = OfflineLook::Off;
	uint8_t offlineLed_ = muteme::kLedOff;
};
