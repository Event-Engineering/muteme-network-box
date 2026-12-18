// Network reset from the MuteMe: hold it for 10 s, starting within 30 s of it appearing at power-up.
// Counted from when it appears, as a MuteMe takes about 6 s to show up after power-up.
#pragma once

#include <cstdint>

class HoldToReset {
public:
	static constexpr uint32_t kWindowMs = 30000;
	static constexpr uint32_t kHoldMs = 10000;

	// Only the first time after power-up opens the window.
	void onAttached(uint32_t nowMs) {
		if (opened_) return;
		opened_ = true;
		windowStartMs_ = nowMs;
	}
	void onPressed(uint32_t nowMs) {
		if (!opened_ || used_ || nowMs - windowStartMs_ >= kWindowMs) return;
		holding_ = true;
		pressedMs_ = nowMs;
	}
	void onReleased() { holding_ = false; }

	// True once, when the hold is long enough.
	bool tick(uint32_t nowMs) {
		if (!holding_ || nowMs - pressedMs_ < kHoldMs) return false;
		holding_ = false;
		used_ = true;
		return true;
	}

private:
	bool opened_ = false;
	bool used_ = false;
	bool holding_ = false;
	uint32_t windowStartMs_ = 0;
	uint32_t pressedMs_ = 0;
};
