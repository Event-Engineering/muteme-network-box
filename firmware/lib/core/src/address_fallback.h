// When to give up on DHCP and use the fallback address, and when to look for DHCP again.
// Only for DHCP mode; a static address is used as it is.
#pragma once

#include <cstdint>

class AddressFallback {
public:
	enum class Action { None, StartDhcp, UseFallback };

	// No answer for this long after the cable goes in: use the fallback.
	static constexpr uint32_t kWaitMs = 30000;
	// On the fallback, look for DHCP this often, for this long, but only while nothing would be cut off:
	// listening for DHCP drops the fallback address.
	static constexpr uint32_t kProbeEveryMs = 60000;
	static constexpr uint32_t kProbeForMs = 15000;
	// The page counts as in use for this long after its last request.
	static constexpr uint32_t kPageQuietMs = 120000;

	void onLinkUp(uint32_t nowMs);
	Action onLinkDown();
	void onLease();
	void onLeaseLost(uint32_t nowMs);
	// busy: Companion is connected, or the page was used recently.
	Action tick(uint32_t nowMs, bool busy);

	bool onFallback() const { return state_ == State::Fallback; }

private:
	enum class State { LinkDown, Waiting, Leased, Fallback, Probing };

	State state_ = State::LinkDown;
	uint32_t sinceMs_ = 0;
};
