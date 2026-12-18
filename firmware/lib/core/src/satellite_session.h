// One connection to Companion's Satellite API, showing the MuteMe as a one-button surface.
// Knows nothing about sockets: the owner passes in received data and the time, and sends what it is given.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "satellite_codec.h"

namespace satellite {

struct SessionEvents {
	std::function<void(const std::string &)> send;
	std::function<void(muteme::Rgb)> colour;
	// The Identify tick box in the surface's settings in Companion.
	std::function<void(bool)> identify;
	// True once Companion has accepted the surface.
	std::function<void(bool)> registered;
};

class Session {
public:
	// Companion closes a connection that is silent for 5 s.
	static constexpr uint32_t kPingIntervalMs = 2000;
	// Every ping gets an answer, so this much silence means the connection is dead.
	static constexpr uint32_t kSilenceTimeoutMs = 7000;
	// After a fast reconnect Companion may still hold the old connection. It then reports the clash to that
	// one and this one hears nothing, so registration has to be retried.
	static constexpr uint32_t kRegisterRetryMs = 2000;
	static constexpr size_t kMaxLineLength = 4096;

	Session(std::string deviceId, std::string productName, SessionEvents events);

	void onConnected(uint32_t nowMs);
	void onData(const char *data, size_t length, uint32_t nowMs);
	void onDisconnected();

	// Call often. Returns false when the connection is dead and should be closed.
	bool tick(uint32_t nowMs);

	// The surface exists in Companion only while a MuteMe is plugged in.
	void setPresent(bool present, uint32_t nowMs);
	void setPressed(bool pressed);
	// Used from the next registration.
	void setProductName(const std::string &name) { productName_ = name; }

	bool registered() const { return registered_; }
	// Companion's reason for turning the surface down, until it accepts it.
	const std::string &addError() const { return addError_; }

private:
	void handle(const Message &message);
	void addDevice(uint32_t nowMs);
	void setRegistered(bool registered);
	void sendKey(bool pressed);
	std::string deviceParam() const;

	const std::string deviceId_;
	std::string productName_;
	const SessionEvents events_;
	LineBuffer lines_{kMaxLineLength};

	bool connected_ = false;
	bool ready_ = false; // BEGIN received
	bool present_ = false;
	bool registered_ = false;
	bool keyDown_ = false; // what Companion has been told
	uint32_t lastReceivedMs_ = 0;
	uint32_t lastPingMs_ = 0;
	uint32_t lastAddMs_ = 0;
	std::string addError_;
};

} // namespace satellite
