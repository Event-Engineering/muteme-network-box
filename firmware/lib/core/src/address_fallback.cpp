#include "address_fallback.h"

void AddressFallback::onLinkUp(uint32_t nowMs) {
	state_ = State::Waiting;
	sinceMs_ = nowMs;
}

AddressFallback::Action AddressFallback::onLinkDown() {
	const bool wasStatic = state_ == State::Fallback;
	state_ = State::LinkDown;
	// Start the next link with DHCP.
	return wasStatic ? Action::StartDhcp : Action::None;
}

void AddressFallback::onLease() { state_ = State::Leased; }

void AddressFallback::onLeaseLost(uint32_t nowMs) {
	if (state_ != State::Leased) return;
	state_ = State::Waiting;
	sinceMs_ = nowMs;
}

AddressFallback::Action AddressFallback::tick(uint32_t nowMs, bool busy) {
	const uint32_t elapsed = nowMs - sinceMs_;
	switch (state_) {
	case State::Waiting:
	case State::Probing:
		if (elapsed < (state_ == State::Waiting ? kWaitMs : kProbeForMs)) return Action::None;
		state_ = State::Fallback;
		sinceMs_ = nowMs;
		return Action::UseFallback;
	case State::Fallback:
		if (busy) {
			sinceMs_ = nowMs; // a full quiet interval before looking
			return Action::None;
		}
		if (elapsed < kProbeEveryMs) return Action::None;
		state_ = State::Probing;
		sinceMs_ = nowMs;
		return Action::StartDhcp;
	default:
		return Action::None;
	}
}
