#include "muteme.h"

#include <algorithm>

namespace muteme {

namespace {
constexpr uint8_t kOffThreshold = 32;
constexpr size_t kTouchByte = 3;
constexpr uint8_t kHeld = 0x01;
constexpr uint8_t kReleased = 0x02;
constexpr uint8_t kStart = 0x04;
} // namespace

bool isMuteMe(uint16_t vendorId, uint16_t productId) {
	return vendorId == kVendorId && (productId == kProductOriginal || productId == kProductMini);
}

uint8_t colourToLed(Rgb colour) {
	const int brightest = std::max({colour.r, colour.g, colour.b});
	if (brightest < kOffThreshold) return kLedOff;

	uint8_t led = kLedOff;
	if (colour.r * 2 >= brightest) led |= kLedRed;
	if (colour.g * 2 >= brightest) led |= kLedGreen;
	if (colour.b * 2 >= brightest) led |= kLedBlue;
	return led;
}

TouchReport parseTouch(const uint8_t *report, size_t length) {
	if (length <= kTouchByte) return TouchReport::None;
	switch (report[kTouchByte]) {
	case kStart:
	case kHeld:
		return TouchReport::Touch;
	case kReleased:
		return TouchReport::Release;
	default:
		return TouchReport::None;
	}
}

TouchChange TouchTracker::onReport(const uint8_t *report, size_t length, uint32_t nowMs) {
	switch (parseTouch(report, length)) {
	case TouchReport::Touch:
		lastTouchMs_ = nowMs;
		if (pressed_) return TouchChange::None;
		pressed_ = true;
		return TouchChange::Pressed;
	case TouchReport::Release:
		return release();
	default:
		return TouchChange::None;
	}
}

TouchChange TouchTracker::tick(uint32_t nowMs) {
	if (pressed_ && nowMs - lastTouchMs_ >= kReleaseTimeoutMs) return release();
	return TouchChange::None;
}

TouchChange TouchTracker::reset() { return release(); }

TouchChange TouchTracker::release() {
	if (!pressed_) return TouchChange::None;
	pressed_ = false;
	return TouchChange::Released;
}

} // namespace muteme
