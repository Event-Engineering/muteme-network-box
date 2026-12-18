// The TCP connection to Companion: connects, reconnects and carries a satellite::Session's data.
// Never blocks, except while looking up a host name. Use it from one task.
#pragma once

#include <cstdint>
#include <string>

#include "satellite_session.h"

class CompanionLink {
public:
	explicit CompanionLink(satellite::Session &session) : session_(session) {}

	// Call often.
	void tick(uint32_t nowMs);
	void send(const std::string &data);
	bool connected() const { return state_ == State::Connected; }
	// For the page: why the last attempt or connection ended, until the next connection.
	const std::string &problem() const { return problem_; }
	uint32_t connectedSinceMs() const { return sinceMs_; }
	unsigned connects() const { return connects_; }

private:
	enum class State { Idle, Connecting, Connected };

	void connect(uint32_t nowMs);
	void checkConnecting(uint32_t nowMs);
	void receive(uint32_t nowMs);
	void close(const char *reason, uint32_t nowMs);

	satellite::Session &session_;
	State state_ = State::Idle;
	int socket_ = -1;
	bool sendFailed_ = false;
	bool quiet_ = false; // the last attempt failed too, so don't fill the log
	std::string host_;
	std::string name_;
	uint32_t sinceMs_ = 0; // when the current state began
	std::string problem_;
	unsigned connects_ = 0;
};
