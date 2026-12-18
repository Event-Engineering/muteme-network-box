// MuteMe protocol: touch reports in, LED colour out. Ported from companion-surface-muteme
// (src/protocol.ts, src/instance.ts), which is tested against a real MuteMe Original.
#pragma once

#include <cstddef>
#include <cstdint>

namespace muteme {

constexpr uint16_t kVendorId = 0x20a0;
constexpr uint16_t kProductOriginal = 0x42da;
constexpr uint16_t kProductMini = 0x42db;

bool isMuteMe(uint16_t vendorId, uint16_t productId);

struct Rgb {
	uint8_t r = 0;
	uint8_t g = 0;
	uint8_t b = 0;
};

// LED value bits.
constexpr uint8_t kLedOff = 0x00;
constexpr uint8_t kLedRed = 0x01;
constexpr uint8_t kLedGreen = 0x02;
constexpr uint8_t kLedBlue = 0x04;
constexpr uint8_t kLedWhite = kLedRed | kLedGreen | kLedBlue;
// Added to a colour to dim it. The plugin doesn't use it; seen working on a MuteMe Original.
constexpr uint8_t kLedDim = 0x10;

// Nearest of the MuteMe's eight colours. A channel is on when it is at least half the brightest one,
// so the hue survives; near-black is off, which is also what an empty Companion button sends.
uint8_t colourToLed(Rgb colour);

enum class TouchReport { None, Touch, Release };

// The MuteMe sends Idle between Held reports while still touched, so Idle is None, not Release.
TouchReport parseTouch(const uint8_t *report, size_t length);

enum class TouchChange { None, Pressed, Released };

// Turns the stream of reports into one press and one release. Times are in ms and may wrap.
class TouchTracker {
public:
	// Held repeats about every 48 ms. This covers a lost Released report.
	static constexpr uint32_t kReleaseTimeoutMs = 250;

	TouchChange onReport(const uint8_t *report, size_t length, uint32_t nowMs);
	TouchChange tick(uint32_t nowMs);
	// The MuteMe was unplugged.
	TouchChange reset();
	bool pressed() const { return pressed_; }

private:
	TouchChange release();

	bool pressed_ = false;
	uint32_t lastTouchMs_ = 0;
};

} // namespace muteme
