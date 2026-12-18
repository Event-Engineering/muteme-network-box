#include "muteme_usb.h"

#include <algorithm>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "muteme.h"
#include "usb/hid.h"
#include "usb/hid_host.h"
#include "usb/usb_host.h"

namespace muteme_usb {

namespace {

constexpr char kTag[] = "usb";

struct Item {
	enum class Type { Connected, Disconnected, Report } type;
	hid_host_device_handle_t handle;
	uint8_t data[sizeof(Event::data)];
	size_t length;
};

QueueHandle_t queue;
hid_host_device_handle_t muteMe = nullptr; // only used by the task that calls next()
uint16_t product = 0;

void post(const Item &item) {
	// Reports may be dropped if the queue is full; the release timeout covers it. Others must arrive.
	const TickType_t wait = item.type == Item::Type::Report ? 0 : portMAX_DELAY;
	if (xQueueSend(queue, &item, wait) != pdTRUE) ESP_LOGW(kTag, "Report dropped");
}

void onInterface(hid_host_device_handle_t handle, hid_host_interface_event_t event, void *) {
	Item item = {};
	item.handle = handle;
	switch (event) {
	case HID_HOST_INTERFACE_EVENT_INPUT_REPORT:
		item.type = Item::Type::Report;
		if (hid_host_device_get_raw_input_report_data(handle, item.data, sizeof item.data, &item.length) == ESP_OK) {
			post(item);
		}
		break;
	case HID_HOST_INTERFACE_EVENT_DISCONNECTED:
		// Closed by next(), on the task that uses the handle, so it can't go while an LED write has it.
		item.type = Item::Type::Disconnected;
		post(item);
		break;
	case HID_HOST_INTERFACE_EVENT_TRANSFER_ERROR:
		ESP_LOGE(kTag, "Transfer error");
		break;
	default:
		break;
	}
}

void onDriver(hid_host_device_handle_t handle, hid_host_driver_event_t event, void *) {
	if (event != HID_HOST_DRIVER_EVENT_CONNECTED) return;
	Item item = {};
	item.type = Item::Type::Connected;
	item.handle = handle;
	post(item);
}

void runHost(void *) {
	for (;;) {
		uint32_t flags = 0;
		usb_host_lib_handle_events(portMAX_DELAY, &flags);
		if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
	}
}

void logDescriptor(hid_host_device_handle_t handle) {
	size_t length = 0;
	const uint8_t *descriptor = hid_host_get_report_descriptor(handle, &length);
	if (!descriptor) return;
	ESP_LOGI(kTag, "Report descriptor, %u bytes:", static_cast<unsigned>(length));
	ESP_LOG_BUFFER_HEX(kTag, descriptor, length);
}

// Returns true if it is a MuteMe and is now in use.
bool open(hid_host_device_handle_t handle) {
	hid_host_device_config_t config = {};
	config.callback = onInterface;
	esp_err_t err = hid_host_device_open(handle, &config);
	if (err != ESP_OK) {
		ESP_LOGE(kTag, "Could not open the device: %s", esp_err_to_name(err));
		return false;
	}

	hid_host_dev_info_t info = {};
	err = hid_host_get_device_info(handle, &info);
	ESP_LOGI(kTag, "Device %04x:%04x", info.VID, info.PID);
	if (err != ESP_OK || !muteme::isMuteMe(info.VID, info.PID) || muteMe) {
		ESP_LOGW(kTag, "Not used: not a MuteMe, or one is already in use");
		hid_host_device_close(handle);
		return false;
	}

	logDescriptor(handle);
	err = hid_host_device_start(handle);
	if (err != ESP_OK) {
		ESP_LOGE(kTag, "Could not start reading: %s", esp_err_to_name(err));
		hid_host_device_close(handle);
		return false;
	}
	muteMe = handle;
	product = info.PID;
	return true;
}

} // namespace

esp_err_t start() {
	queue = xQueueCreate(16, sizeof(Item));
	ESP_RETURN_ON_FALSE(queue, ESP_ERR_NO_MEM, kTag, "queue");

	usb_host_config_t host = {};
	host.intr_flags = ESP_INTR_FLAG_LEVEL1;
	ESP_RETURN_ON_ERROR(usb_host_install(&host), kTag, "USB host");
	// Above the web server (5), so a busy page can't stop the MuteMe being polled: it keeps only its latest
	// report, so a short tap can come and go between two polls.
	ESP_RETURN_ON_FALSE(xTaskCreate(runHost, "usb_host", 4096, nullptr, 11, nullptr) == pdPASS, ESP_ERR_NO_MEM, kTag,
						"task");

	hid_host_driver_config_t hid = {};
	hid.create_background_task = true;
	hid.task_priority = 10;
	hid.stack_size = 4096;
	hid.core_id = tskNO_AFFINITY;
	hid.callback = onDriver;
	ESP_RETURN_ON_ERROR(hid_host_install(&hid), kTag, "HID host");
	ESP_LOGI(kTag, "Waiting for a MuteMe");
	return ESP_OK;
}

bool next(Event &event, uint32_t timeoutMs) {
	Item item;
	if (xQueueReceive(queue, &item, pdMS_TO_TICKS(timeoutMs)) != pdTRUE) return false;
	if (item.type == Item::Type::Connected) {
		event.type = Event::Type::Attached;
		return open(item.handle);
	}
	if (item.type == Item::Type::Disconnected) {
		const bool ours = item.handle == muteMe;
		if (ours) muteMe = nullptr;
		hid_host_device_close(item.handle);
		event.type = Event::Type::Detached;
		return ours;
	}
	if (item.handle != muteMe) return false;
	event.type = Event::Type::Report;
	event.length = item.length;
	std::copy_n(item.data, item.length, event.data);
	return true;
}

uint16_t productId() { return muteMe ? product : 0; }

esp_err_t setLed(uint8_t led) {
	if (!muteMe) return ESP_ERR_INVALID_STATE;
	// The leading 0x00 in the plugin's report is the report ID, which goes separately here.
	return hid_class_request_set_report(muteMe, HID_REPORT_TYPE_OUTPUT, 0, &led, sizeof led);
}

} // namespace muteme_usb
