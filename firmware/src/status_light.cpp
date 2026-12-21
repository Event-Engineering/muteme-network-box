#include "status_light.h"

#include <algorithm>
#include <atomic>

#include "board.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"

namespace status_light {

namespace {

constexpr char kTag[] = "status";
constexpr uint32_t kLampTestMs = 500;
constexpr uint32_t kRefreshMs = 125;
constexpr uint32_t kIdentifyFlashMs = 250;
constexpr uint32_t kTouchMinMs = 150;
constexpr uint32_t kMissingBlinkMs = 1000;

std::atomic<Status> wanted{Status::Starting};
std::atomic<bool> faulty{false};
std::atomic<int64_t> identifyUntilUs{0};
std::atomic<Brightness> brightness{Brightness::Normal};
std::atomic<bool> mutemePresent{false};
std::atomic<bool> held{false};
std::atomic<int64_t> touchedUntilUs{0};
std::atomic<TaskHandle_t> task{nullptr};
led_strip_handle_t strip;

void setFull(uint8_t r, uint8_t g, uint8_t b) {
	led_strip_set_pixel(strip, 0, r, g, b);
	led_strip_refresh(strip);
}

// A quarter, but never so low that a colour loses a channel.
uint8_t dimmed(uint8_t level) { return level == 0 ? 0 : std::max(1, level / 4); }

void set(uint8_t r, uint8_t g, uint8_t b) {
	switch (brightness.load()) {
	case Brightness::Off:
		setFull(0, 0, 0);
		break;
	case Brightness::Dim:
		setFull(dimmed(r), dimmed(g), dimmed(b));
		break;
	default:
		setFull(r, g, b);
		break;
	}
}

void run(void *) {
	set(40, 0, 0);
	vTaskDelay(pdMS_TO_TICKS(kLampTestMs));
	set(0, 40, 0);
	vTaskDelay(pdMS_TO_TICKS(kLampTestMs));
	set(0, 0, 40);
	vTaskDelay(pdMS_TO_TICKS(kLampTestMs));

	for (;;) {
		const int64_t nowUs = esp_timer_get_time();
		const bool flash = nowUs / 1000 / kIdentifyFlashMs % 2 == 0;
		if (nowUs < identifyUntilUs) {
			const uint8_t white = flash ? 60 : 0;
			setFull(white, white, white);
			vTaskDelay(pdMS_TO_TICKS(kRefreshMs));
			continue;
		}
		uint8_t r = 0, g = 0, b = 0;
		bool network = true;
		switch (current()) {
		case Status::Starting:
			r = g = b = 15;
			network = false;
			break;
		case Status::Fault:
			r = flash ? 60 : 0;
			network = false;
			break;
		case Status::NoLink:
			r = 40;
			break;
		case Status::NoAddress:
			r = 40, g = 16;
			break;
		case Status::Online:
			b = 40;
			break;
		case Status::Connected:
			g = 40;
			break;
		}
		const int64_t touchedLeftUs = touchedUntilUs - nowUs;
		const bool dark = network && (held || touchedLeftUs > 0 ||
									  (!mutemePresent && nowUs / 1000 / kMissingBlinkMs % 2 == 1));
		if (dark) set(0, 0, 0);
		else set(r, g, b);
		// Woken early by a touch; back on time when the shortest touch has been shown.
		uint32_t waitMs = kRefreshMs;
		if (touchedLeftUs > 0) waitMs = std::min<uint32_t>(waitMs, touchedLeftUs / 1000 + 1);
		ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs));
	}
}

} // namespace

esp_err_t start() {
	led_strip_config_t config = {};
	config.strip_gpio_num = board::kStatusLed;
	config.max_leds = 1;
	config.led_model = LED_MODEL_WS2812;
	config.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;

	led_strip_rmt_config_t rmt = {};
	rmt.resolution_hz = 10 * 1000 * 1000;

	ESP_RETURN_ON_ERROR(led_strip_new_rmt_device(&config, &rmt, &strip), kTag, "LED driver");
	TaskHandle_t handle = nullptr;
	ESP_RETURN_ON_FALSE(xTaskCreate(run, "status", 3072, nullptr, 2, &handle) == pdPASS, ESP_ERR_NO_MEM, kTag, "task");
	task = handle;
	return ESP_OK;
}

void identify(uint32_t forMs) { identifyUntilUs = esp_timer_get_time() + int64_t(forMs) * 1000; }

void setBrightness(Brightness wantedBrightness) { brightness = wantedBrightness; }

void touched(bool pressed) {
	held = pressed;
	if (pressed) touchedUntilUs = esp_timer_get_time() + int64_t(kTouchMinMs) * 1000;
	if (TaskHandle_t t = task) xTaskNotifyGive(t);
}

void setMuteMePresent(bool present) { mutemePresent = present; }

void show(Status status) {
	if (status == Status::Fault) faulty = true;
	else wanted = status;
}

Status current() { return faulty ? Status::Fault : wanted.load(); }

const char *name(Status status) {
	switch (status) {
	case Status::Starting:
		return "Starting";
	case Status::Fault:
		return "Fault";
	case Status::NoLink:
		return "No Ethernet link";
	case Status::NoAddress:
		return "Waiting for an address";
	case Status::Online:
		return "On the network";
	case Status::Connected:
		return "Connected to Companion";
	}
	return "Unknown";
}

} // namespace status_light
