#include "status_light.h"

#include <atomic>

#include "board.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"

namespace status_light {

namespace {

constexpr char kTag[] = "status";
constexpr uint32_t kLampTestMs = 500;
constexpr uint32_t kRefreshMs = 250;

std::atomic<Status> wanted{Status::Starting};
std::atomic<bool> faulty{false};
led_strip_handle_t strip;

void set(uint8_t r, uint8_t g, uint8_t b) {
	led_strip_set_pixel(strip, 0, r, g, b);
	led_strip_refresh(strip);
}

void run(void *) {
	set(40, 0, 0);
	vTaskDelay(pdMS_TO_TICKS(kLampTestMs));
	set(0, 40, 0);
	vTaskDelay(pdMS_TO_TICKS(kLampTestMs));
	set(0, 0, 40);
	vTaskDelay(pdMS_TO_TICKS(kLampTestMs));

	for (bool flash = false;; flash = !flash) {
		switch (current()) {
		case Status::Starting:
			set(15, 15, 15);
			break;
		case Status::Fault:
			set(flash ? 60 : 0, 0, 0);
			break;
		case Status::NoLink:
			set(40, 0, 0);
			break;
		case Status::NoAddress:
			set(40, 16, 0);
			break;
		case Status::Online:
			set(0, 0, 40);
			break;
		case Status::Connected:
			set(0, 40, 0);
			break;
		}
		vTaskDelay(pdMS_TO_TICKS(kRefreshMs));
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
	ESP_RETURN_ON_FALSE(xTaskCreate(run, "status", 3072, nullptr, 2, nullptr) == pdPASS, ESP_ERR_NO_MEM, kTag, "task");
	return ESP_OK;
}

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
