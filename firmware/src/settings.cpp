#include "settings.h"

#include <mutex>

#include "esp_log.h"
#include "nvs.h"

namespace settings {

namespace {

constexpr char kTag[] = "settings";
constexpr char kNamespace[] = "muteme-box";
constexpr char kCompanionKey[] = "companion";

std::mutex mutex;
std::string companion;

} // namespace

void load() {
	nvs_handle_t nvs;
	if (nvs_open(kNamespace, NVS_READONLY, &nvs) != ESP_OK) return; // nothing saved yet
	char text[64];
	size_t length = sizeof text;
	if (nvs_get_str(nvs, kCompanionKey, text, &length) == ESP_OK) {
		const std::lock_guard lock(mutex);
		companion = text;
	}
	nvs_close(nvs);
	ESP_LOGI(kTag, "Companion address: %s", companion.empty() ? "not set" : companion.c_str());
}

std::string companionHost() {
	const std::lock_guard lock(mutex);
	return companion;
}

esp_err_t setCompanionHost(const std::string &host) {
	nvs_handle_t nvs;
	esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &nvs);
	if (err != ESP_OK) return err;
	err = nvs_set_str(nvs, kCompanionKey, host.c_str());
	if (err == ESP_OK) err = nvs_commit(nvs);
	nvs_close(nvs);
	if (err != ESP_OK) return err;
	ESP_LOGI(kTag, "Companion address set to %s", host.empty() ? "nothing" : host.c_str());
	const std::lock_guard lock(mutex);
	companion = host;
	return ESP_OK;
}

} // namespace settings
