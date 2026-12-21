#include "app.h"
#include "bonjour.h"
#include "esp_app_desc.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "ethernet.h"
#include "log_buffer.h"
#include "ntp.h"
#include "nvs_flash.h"
#include "restart.h"
#include "settings.h"
#include "status_light.h"
#include "update.h"
#include "web.h"

namespace {

constexpr char kTag[] = "main";

// Report a failed part on the light and carry on, so whatever still works can be used to find out why.
void check(const char *part, esp_err_t err) {
	if (err == ESP_OK) return;
	ESP_LOGE(kTag, "%s failed: %s", part, esp_err_to_name(err));
	status_light::show(status_light::Status::Fault);
}

} // namespace

extern "C" void app_main(void) {
	restart::begin();
	log_buffer::start();
	ESP_LOGI(kTag, "MuteMe network box, firmware %s, started by: %s", esp_app_get_description()->version,
			 restart::lastReason().c_str());

	esp_err_t err = nvs_flash_init();
	if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_LOGW(kTag, "Settings storage unusable, erasing it");
		err = nvs_flash_erase();
		if (err == ESP_OK) err = nvs_flash_init();
	}
	check("Settings storage", err);
	settings::load();
	status_light::setBrightness(settings::box().statusLight);
	check("Status light", status_light::start()); // after the settings, so a dark box stays dark from the start

	check("Network stack", esp_netif_init());
	check("Event loop", esp_event_loop_create_default());
	const esp_err_t webErr = web::start();
	check("Web page", webErr);
	if (webErr == ESP_OK) {
		// With the page up and an address, another update can get in, so this firmware is safe to keep.
		esp_event_handler_register(
			IP_EVENT, IP_EVENT_ETH_GOT_IP, [](void *, esp_event_base_t, int32_t, void *) { update::confirm(); }, nullptr);
	}
	check("Clock", ntp::start());
	check("Ethernet", ethernet::start(settings::network()));
	check("Bonjour", bonjour::start());
	check("MuteMe", app::start());
}
