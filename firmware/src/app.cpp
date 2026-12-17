#include "app.h"

#include <atomic>
#include <cstdio>

#include "companion_link.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "ethernet.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_chooser.h"
#include "muteme.h"
#include "muteme_usb.h"
#include "satellite_session.h"
#include "settings.h"
#include "status_light.h"

namespace app {

namespace {

constexpr char kTag[] = "app";
constexpr uint32_t kLoopMs = 10;
constexpr uint32_t kLedRetryMs = 500;

std::atomic<bool> attached{false};
std::atomic<bool> connected{false};
std::atomic<bool> registered{false};

uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

// Stays the same for the life of the board, so Companion remembers the surface's settings.
std::string deviceId() {
	uint8_t mac[6] = {};
	esp_read_mac(mac, ESP_MAC_ETH);
	char text[32];
	snprintf(text, sizeof text, "muteme-box:%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	return text;
}

class Box {
public:
	void run() {
		for (;;) {
			muteme_usb::Event event;
			if (muteme_usb::next(event, kLoopMs)) handle(event);
			handle(touch_.tick(nowMs()));
			link_.tick(nowMs());
			connected = link_.connected();
			updateLed();
		}
	}

private:
	void handle(const muteme_usb::Event &event) {
		switch (event.type) {
		case muteme_usb::Event::Type::Attached:
			ESP_LOGI(kTag, "MuteMe attached");
			attached = true;
			shown_ = kUnknown;
			session_.setPresent(true, nowMs());
			break;
		case muteme_usb::Event::Type::Detached:
			ESP_LOGW(kTag, "MuteMe unplugged");
			attached = false;
			handle(touch_.reset());
			session_.setPresent(false, nowMs());
			break;
		case muteme_usb::Event::Type::Report:
			handle(touch_.onReport(event.data, event.length, nowMs()));
			break;
		}
	}

	void handle(muteme::TouchChange change) {
		if (change == muteme::TouchChange::None) return;
		const bool pressed = change == muteme::TouchChange::Pressed;
		ESP_LOGI(kTag, "%s", pressed ? "Pressed" : "Released");
		session_.setPressed(pressed);
	}

	void onRegistered(bool on) {
		ESP_LOGI(kTag, "%s", on ? "Companion has the surface" : "Surface gone from Companion");
		registered = on;
		if (on) {
			status_light::show(status_light::Status::Connected);
			return;
		}
		led_.onDisconnected();
		// With no network, the light already says so.
		if (!ethernet::address().empty()) status_light::show(status_light::Status::Online);
	}

	void updateLed() {
		if (!attached) return;
		const int wanted = led_.at(nowMs());
		if (wanted == shown_ || (failed_ && nowMs() - failedMs_ < kLedRetryMs)) return;
		const esp_err_t err = muteme_usb::setLed(static_cast<uint8_t>(wanted));
		failed_ = err != ESP_OK;
		if (failed_) {
			failedMs_ = nowMs();
			ESP_LOGE(kTag, "LED write failed: %s", esp_err_to_name(err));
		} else {
			shown_ = wanted;
		}
	}

	static constexpr int kUnknown = -1;

	muteme::TouchTracker touch_;
	LedChooser led_;
	int shown_ = kUnknown;
	bool failed_ = false;
	uint32_t failedMs_ = 0;
	satellite::Session session_{deviceId(), "MuteMe box",
								{[this](const std::string &line) { link_.send(line); },
								 [this](muteme::Rgb colour) { led_.setColour(colour); },
								 [this](bool on) { led_.setIdentify(on, nowMs()); },
								 [this](bool on) { onRegistered(on); }}};
	CompanionLink link_{session_};
};

void run(void *) {
	static Box box;
	box.run();
}

} // namespace

esp_err_t start() {
	ESP_RETURN_ON_ERROR(muteme_usb::start(), kTag, "USB");
	ESP_RETURN_ON_FALSE(xTaskCreate(run, "app", 8192, nullptr, 4, nullptr) == pdPASS, ESP_ERR_NO_MEM, kTag, "task");
	return ESP_OK;
}

std::string status() {
	std::string text = attached ? "MuteMe: plugged in" : "MuteMe: not found";
	text += "\nCompanion: ";
	if (registered) text += "connected, surface added";
	else if (connected) text += attached ? "connected, waiting for it to add the surface" : "connected, no MuteMe to add";
	else text += settings::companionHost().empty() ? "no address set" : "not connected, trying";
	return text;
}

} // namespace app
