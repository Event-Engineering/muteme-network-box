#include "app.h"

#include <atomic>
#include <cstdio>

#include "board.h"
#include "companion_link.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "ethernet.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hold_to_reset.h"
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
constexpr uint32_t kBootHoldMs = 5000;
constexpr uint32_t kResetFlashMs = 2000;
constexpr uint32_t kIdentifyMs = 10000;

std::atomic<bool> attached{false};
std::atomic<bool> connected{false};
std::atomic<bool> registered{false};
std::atomic<bool> identifyAsked{false};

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
			if (settings::generation() != settingsSeen_) {
				settingsSeen_ = settings::generation();
				const BoxConfig box = settings::box();
				led_.setOfflineLook(box.look, box.colour);
			}
			if (identifyAsked.exchange(false)) {
				led_.identifyUntil(nowMs() + kIdentifyMs);
				status_light::identify(kIdentifyMs);
			}
			muteme_usb::Event event;
			if (muteme_usb::next(event, kLoopMs)) handle(event);
			handle(touch_.tick(nowMs()));
			link_.tick(nowMs());
			connected = link_.connected();
			ethernet::setCompanionConnected(connected);
			if (holdReset_.tick(nowMs())) resetNetwork("MuteMe held");
			if (bootHeld()) resetNetwork("BOOT held");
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
			holdReset_.onAttached(nowMs());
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
		if (pressed) holdReset_.onPressed(nowMs());
		else holdReset_.onReleased();
		session_.setPressed(pressed);
	}

	void onRegistered(bool on) {
		ESP_LOGI(kTag, "%s", on ? "Companion has the surface" : "Surface gone from Companion");
		registered = on;
		led_.setConnected(on);
		if (on) {
			status_light::show(status_light::Status::Connected);
			return;
		}
		// With no network, the light already says so.
		if (!ethernet::address().empty()) status_light::show(status_light::Status::Online);
	}

	bool bootHeld() {
		if (gpio_get_level(board::kBootButton) != 0) {
			bootSinceMs_ = 0;
			return false;
		}
		if (bootSinceMs_ == 0) bootSinceMs_ = nowMs() | 1;
		return nowMs() - bootSinceMs_ >= kBootHoldMs;
	}

	// Back to DHCP, flash white quickly to say so, and restart.
	void resetNetwork(const char *why) {
		ESP_LOGW(kTag, "%s: resetting the network settings to DHCP and restarting", why);
		session_.setPressed(false);
		const esp_err_t err = settings::resetNetwork();
		if (err != ESP_OK) ESP_LOGE(kTag, "Reset failed: %s", esp_err_to_name(err));
		status_light::show(status_light::Status::Starting);
		for (uint32_t t = 0; t < kResetFlashMs; t += 100) {
			if (attached) muteme_usb::setLed((t / 100) % 2 ? muteme::kLedOff : muteme::kLedWhite);
			vTaskDelay(pdMS_TO_TICKS(100));
		}
		esp_restart();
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
	HoldToReset holdReset_;
	uint32_t bootSinceMs_ = 0;
	uint32_t settingsSeen_ = UINT32_MAX;
	LedChooser led_;
	int shown_ = kUnknown;
	bool failed_ = false;
	uint32_t failedMs_ = 0;
	satellite::Session session_{deviceId(), displayName(settings::box()),
								{[this](const std::string &line) { link_.send(line); },
								 [this](muteme::Rgb colour) { led_.setColour(colour); },
								 [this](bool on) { led_.setIdentify(on); },
								 [this](bool on) { onRegistered(on); }}};
	CompanionLink link_{session_};
};

void run(void *) {
	static Box box;
	box.run();
}

} // namespace

esp_err_t start() {
	gpio_config_t boot = {};
	boot.pin_bit_mask = 1ULL << board::kBootButton;
	boot.mode = GPIO_MODE_INPUT;
	boot.pull_up_en = GPIO_PULLUP_ENABLE;
	ESP_RETURN_ON_ERROR(gpio_config(&boot), kTag, "BOOT button");
	ESP_RETURN_ON_ERROR(muteme_usb::start(), kTag, "USB");
	ESP_RETURN_ON_FALSE(xTaskCreate(run, "app", 8192, nullptr, 4, nullptr) == pdPASS, ESP_ERR_NO_MEM, kTag, "task");
	return ESP_OK;
}

void identify() { identifyAsked = true; }

std::string status() {
	std::string text = attached ? "MuteMe: plugged in" : "MuteMe: not found";
	text += "\nCompanion: ";
	if (registered) text += "connected, surface added";
	else if (connected) text += attached ? "connected, waiting for it to add the surface" : "connected, no MuteMe to add";
	else text += settings::companionHost().empty() ? "no address set" : "not connected, trying";
	return text;
}

} // namespace app
