#include "companion_link.h"

#include <atomic>
#include <cerrno>
#include <cstring>

#include "esp_log.h"
#include "ethernet.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/netdb.h"
#include "lwip/sockets.h"
#include "settings.h"

namespace {

constexpr char kTag[] = "companion";
constexpr uint16_t kPort = 16622;
constexpr uint32_t kRetryMs = 2000;
constexpr uint32_t kConnectTimeoutMs = 4000;

} // namespace

struct CompanionLookup {
	std::string host;
	std::atomic<bool> done{false};
	uint32_t address = 0; // IPv4 in network order; 0 if not found. Read only once done.
};

namespace {

// Its own task, given its own share of the lookup, so the link can lose interest without waiting for it.
void lookUp(void *arg) {
	auto *lookup = static_cast<std::shared_ptr<CompanionLookup> *>(arg);
	addrinfo hints = {};
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	addrinfo *found = nullptr;
	if (getaddrinfo((*lookup)->host.c_str(), nullptr, &hints, &found) == 0 && found) {
		(*lookup)->address = reinterpret_cast<sockaddr_in *>(found->ai_addr)->sin_addr.s_addr;
	}
	if (found) freeaddrinfo(found);
	(*lookup)->done = true;
	delete lookup;
	vTaskDelete(nullptr);
}

} // namespace

void CompanionLink::tick(uint32_t nowMs) {
	const std::string host = settings::companionHost();
	const std::string name = displayName(settings::box());
	if (host != host_ || name != name_) {
		// Reconnecting is how Companion learns a new name: it drops the surface and adds it again.
		if (state_ != State::Idle) close(host != host_ ? "the address was changed" : "the name was changed", nowMs);
		host_ = host;
		name_ = name;
		session_.setProductName(name);
		quiet_ = false;
		sinceMs_ = nowMs - kRetryMs; // try straight away
	}

	const bool online = !ethernet::address().empty();
	switch (state_) {
	case State::Idle:
		if (online && !host_.empty() && nowMs - sinceMs_ >= kRetryMs) connect(nowMs);
		break;
	case State::Resolving:
		if (!online) close("the network went away", nowMs);
		else checkResolving(nowMs);
		break;
	case State::Connecting:
		if (!online) close("the network went away", nowMs);
		else checkConnecting(nowMs);
		break;
	case State::Connected:
		// Closing at once, rather than when Companion goes quiet, puts a stale colour out sooner.
		if (!online) {
			close("the network went away", nowMs);
			break;
		}
		receive(nowMs);
		if (state_ != State::Connected) break;
		if (!session_.tick(nowMs)) close("Companion stopped answering", nowMs);
		else if (sendFailed_) close("sending failed", nowMs);
		break;
	}
}

void CompanionLink::connect(uint32_t nowMs) {
	sinceMs_ = nowMs;
	in_addr literal = {};
	if (inet_pton(AF_INET, host_.c_str(), &literal) == 1) {
		open(literal.s_addr, nowMs);
		return;
	}
	// A lookup can take seconds when the name server doesn't answer, and this task has the MuteMe to watch.
	auto lookup = std::make_shared<CompanionLookup>();
	lookup->host = host_;
	auto *forTask = new std::shared_ptr<CompanionLookup>(lookup);
	if (xTaskCreate(lookUp, "lookup", 4096, forTask, 4, nullptr) != pdPASS) {
		delete forTask;
		problem_ = "out of memory";
		return;
	}
	lookup_ = std::move(lookup);
	state_ = State::Resolving;
}

void CompanionLink::checkResolving(uint32_t nowMs) {
	if (!lookup_->done) return;
	const uint32_t address = lookup_->address;
	lookup_.reset();
	state_ = State::Idle;
	sinceMs_ = nowMs;
	if (address == 0) {
		if (!quiet_) ESP_LOGW(kTag, "Could not find %s, will keep trying", host_.c_str());
		quiet_ = true;
		problem_ = "could not find " + host_;
		return;
	}
	open(address, nowMs);
}

void CompanionLink::open(uint32_t address, uint32_t nowMs) {
	sinceMs_ = nowMs;
	socket_ = socket(AF_INET, SOCK_STREAM, 0);
	if (socket_ < 0) {
		ESP_LOGE(kTag, "No socket: %s", strerror(errno));
		return;
	}
	const int on = 1;
	setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
	fcntl(socket_, F_SETFL, fcntl(socket_, F_GETFL, 0) | O_NONBLOCK);
	state_ = State::Connecting;
	sockaddr_in to = {};
	to.sin_family = AF_INET;
	to.sin_port = htons(kPort);
	to.sin_addr.s_addr = address;
	char ip[INET_ADDRSTRLEN] = {};
	inet_ntop(AF_INET, &to.sin_addr, ip, sizeof ip);
	if (!quiet_) {
		if (host_ == ip) ESP_LOGI(kTag, "Connecting to %s", ip);
		else ESP_LOGI(kTag, "Connecting to %s (%s)", host_.c_str(), ip);
	}
	if (::connect(socket_, reinterpret_cast<sockaddr *>(&to), sizeof to) != 0 && errno != EINPROGRESS) {
		close(strerror(errno), nowMs);
	}
}

void CompanionLink::checkConnecting(uint32_t nowMs) {
	fd_set writable;
	FD_ZERO(&writable);
	FD_SET(socket_, &writable);
	timeval none = {};
	if (select(socket_ + 1, nullptr, &writable, nullptr, &none) <= 0) {
		if (nowMs - sinceMs_ >= kConnectTimeoutMs) close("no answer", nowMs);
		return;
	}
	int error = 0;
	socklen_t size = sizeof error;
	getsockopt(socket_, SOL_SOCKET, SO_ERROR, &error, &size);
	if (error != 0) {
		close(strerror(error), nowMs);
		return;
	}
	ESP_LOGI(kTag, "Connected to %s", host_.c_str());
	state_ = State::Connected;
	sinceMs_ = nowMs;
	sendFailed_ = false;
	quiet_ = false;
	problem_.clear();
	connects_++;
	session_.onConnected(nowMs);
}

void CompanionLink::receive(uint32_t nowMs) {
	char data[512];
	for (;;) {
		const int length = recv(socket_, data, sizeof data, 0);
		if (length > 0) {
			session_.onData(data, length, nowMs);
		} else if (length == 0) {
			close("Companion closed the connection", nowMs);
			return;
		} else {
			if (errno != EAGAIN && errno != EWOULDBLOCK) close(strerror(errno), nowMs);
			return;
		}
	}
}

void CompanionLink::send(const std::string &data) {
	if (state_ != State::Connected || sendFailed_) return;
	// These are short lines. If one doesn't fit in the send buffer, the connection is already in trouble, and
	// half a line can't be taken back. tick() closes it, as this may be called from inside the session.
	if (::send(socket_, data.data(), data.size(), 0) != static_cast<int>(data.size())) sendFailed_ = true;
}

void CompanionLink::close(const char *reason, uint32_t nowMs) {
	if (!quiet_) ESP_LOGW(kTag, "Not connected: %s. Will keep trying", reason);
	problem_ = reason;
	quiet_ = state_ == State::Connecting;
	if (socket_ >= 0) ::close(socket_);
	socket_ = -1;
	lookup_.reset();
	const bool wasConnected = state_ == State::Connected;
	state_ = State::Idle;
	sinceMs_ = nowMs;
	if (wasConnected) session_.onDisconnected();
}
