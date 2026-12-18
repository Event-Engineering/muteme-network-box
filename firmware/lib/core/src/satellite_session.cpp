#include "satellite_session.h"

#include <utility>

namespace satellite {

namespace {
const char kConfigFields[] =
	R"([{"id":"identify","type":"checkbox","label":"Identify","description":"Flash the MuteMe","default":false}])";
}

Session::Session(std::string deviceId, std::string productName, SessionEvents events)
	: deviceId_(std::move(deviceId)), productName_(std::move(productName)), events_(std::move(events)) {}

std::string Session::deviceParam() const { return " DEVICEID=" + quote(deviceId_); }

void Session::onConnected(uint32_t nowMs) {
	lines_.clear();
	connected_ = true;
	ready_ = false;
	keyDown_ = false;
	lastReceivedMs_ = nowMs;
	lastPingMs_ = nowMs;
}

void Session::onDisconnected() {
	connected_ = false;
	ready_ = false;
	keyDown_ = false;
	setRegistered(false);
}

void Session::onData(const char *data, size_t length, uint32_t nowMs) {
	lastReceivedMs_ = nowMs;
	const bool wasReady = ready_;
	lines_.push(data, length, [this](const std::string &line) { handle(parseLine(line)); });
	if (ready_ && !wasReady && present_) addDevice(nowMs);
}

bool Session::tick(uint32_t nowMs) {
	if (!connected_) return true;
	if (nowMs - lastReceivedMs_ >= kSilenceTimeoutMs) return false;
	if (nowMs - lastPingMs_ >= kPingIntervalMs) {
		lastPingMs_ = nowMs;
		events_.send("PING\n");
	}
	if (ready_ && present_ && !registered_ && nowMs - lastAddMs_ >= kRegisterRetryMs) addDevice(nowMs);
	return true;
}

void Session::setPresent(bool present, uint32_t nowMs) {
	if (present == present_) return;
	present_ = present;
	if (!ready_) return;
	if (present) {
		addDevice(nowMs);
	} else {
		setPressed(false);
		// Sent even if not registered yet: the reply to ADD-DEVICE may still be on its way.
		events_.send("REMOVE-DEVICE" + deviceParam() + "\n");
		setRegistered(false);
	}
}

void Session::setPressed(bool pressed) {
	if (!registered_ || pressed == keyDown_) return;
	keyDown_ = pressed;
	events_.send("KEY-PRESS" + deviceParam() + " KEY=0 PRESSED=" + (pressed ? "1" : "0") + "\n");
}

void Session::addDevice(uint32_t nowMs) {
	lastAddMs_ = nowMs;
	events_.send("ADD-DEVICE" + deviceParam() + " PRODUCT_NAME=" + quote(productName_) +
				 " KEYS_TOTAL=1 KEYS_PER_ROW=1 COLORS=hex BITMAPS=0 TEXT=0 BRIGHTNESS=0 CONFIG_FIELDS=" +
				 quote(base64Encode(kConfigFields)) + "\n");
}

void Session::setRegistered(bool registered) {
	if (registered == registered_) return;
	registered_ = registered;
	events_.registered(registered);
}

void Session::handle(const Message &message) {
	if (message.command == "BEGIN") {
		ready_ = true;
		return;
	}
	if (message.command == "PING") {
		events_.send("PONG\n");
		return;
	}

	// Everything else is about this surface, or not for us.
	if (message.value("DEVICEID") != deviceId_ || !present_) return;

	if (message.command == "ADD-DEVICE") {
		// "Already added" means an earlier reply was missed. Other errors are retried by tick().
		if (message.has("OK") || message.value("MESSAGE") == "Device already added") {
			addError_.clear();
			setRegistered(true);
		} else if (message.has("ERROR")) {
			addError_ = message.value("MESSAGE");
			if (addError_.empty()) addError_ = "refused";
		}
	} else if (message.command == "KEY-STATE") {
		// A colour that is missing or unreadable is shown as off, never as the previous colour.
		events_.colour(parseColour(message.value("COLOR")).value_or(muteme::Rgb{}));
	} else if (message.command == "KEYS-CLEAR") {
		events_.colour(muteme::Rgb{});
	} else if (message.command == "DEVICE-CONFIG") {
		const auto config = base64Decode(message.value("CONFIG"));
		// Companion sends compact JSON, so one known flag does not need a JSON parser.
		if (config) events_.identify(config->find(R"("identify":true)") != std::string::npos);
	}
}

} // namespace satellite
