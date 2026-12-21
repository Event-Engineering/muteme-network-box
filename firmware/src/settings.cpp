#include "settings.h"

#include <atomic>
#include <mutex>

#include "esp_log.h"
#include "nvs.h"

namespace settings {

namespace {

constexpr char kTag[] = "settings";
constexpr char kNamespace[] = "muteme-box";
constexpr char kCompanionKey[] = "companion";
constexpr char kDhcpKey[] = "dhcp";
constexpr char kIpKey[] = "ip";
constexpr char kMaskKey[] = "mask";
constexpr char kGatewayKey[] = "gateway";
constexpr char kNameKey[] = "name";
constexpr char kLookKey[] = "offline_look";
constexpr char kColourKey[] = "offline_led";
constexpr char kStatusLightKey[] = "status_light";
constexpr char kMuteMeLightKey[] = "muteme_light";

std::mutex mutex;
std::string companion;
NetworkConfig net;
BoxConfig boxConfig;
std::atomic<uint32_t> changes{0};

void logNetwork(const char *prefix, const NetworkConfig &config) {
	if (config.dhcp) {
		ESP_LOGI(kTag, "%s: DHCP", prefix);
	} else {
		ESP_LOGI(kTag, "%s: static %s mask %s gateway %s", prefix, formatIpv4(config.ip).c_str(),
				 formatIpv4(config.mask).c_str(), config.gateway ? formatIpv4(config.gateway).c_str() : "none");
	}
}

} // namespace

void load() {
	nvs_handle_t nvs;
	if (nvs_open(kNamespace, NVS_READONLY, &nvs) == ESP_OK) {
		const std::lock_guard lock(mutex);
		char text[64];
		size_t length = sizeof text;
		if (nvs_get_str(nvs, kCompanionKey, text, &length) == ESP_OK) companion = text;
		length = sizeof text;
		if (nvs_get_str(nvs, kNameKey, text, &length) == ESP_OK) boxConfig.name = text;
		length = sizeof text;
		if (nvs_get_str(nvs, kLookKey, text, &length) == ESP_OK) boxConfig.look = lookFromName(text).value_or(OfflineLook::Off);
		uint8_t colour = 0;
		if (nvs_get_u8(nvs, kColourKey, &colour) == ESP_OK && colour >= 1 && colour <= 7) boxConfig.colour = colour;
		length = sizeof text;
		if (nvs_get_str(nvs, kStatusLightKey, text, &length) == ESP_OK) {
			boxConfig.statusLight = brightnessFromName(text).value_or(Brightness::Normal);
		}
		length = sizeof text;
		if (nvs_get_str(nvs, kMuteMeLightKey, text, &length) == ESP_OK && brightnessFromName(text) == Brightness::Dim) {
			boxConfig.muteMe = Brightness::Dim;
		}

		uint8_t dhcp = 1;
		NetworkConfig stored;
		if (nvs_get_u8(nvs, kDhcpKey, &dhcp) == ESP_OK && !dhcp && nvs_get_u32(nvs, kIpKey, &stored.ip) == ESP_OK &&
			nvs_get_u32(nvs, kMaskKey, &stored.mask) == ESP_OK && nvs_get_u32(nvs, kGatewayKey, &stored.gateway) == ESP_OK) {
			stored.dhcp = false;
			net = stored;
		}
		nvs_close(nvs);
	}
	ESP_LOGI(kTag, "Name: %s, LED when Companion does not have it: %s %s", displayName(boxConfig).c_str(),
			 lookName(boxConfig.look), colourName(boxConfig.colour));
	ESP_LOGI(kTag, "Brightness: status light %s, MuteMe %s", brightnessName(boxConfig.statusLight),
			 brightnessName(boxConfig.muteMe));
	ESP_LOGI(kTag, "Companion address: %s", companion.empty() ? "not set" : companion.c_str());
	logNetwork("Box address", net);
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
	changes++;
	return ESP_OK;
}

BoxConfig box() {
	const std::lock_guard lock(mutex);
	return boxConfig;
}

esp_err_t setBox(const BoxConfig &config) {
	nvs_handle_t nvs;
	esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &nvs);
	if (err != ESP_OK) return err;
	err = nvs_set_str(nvs, kNameKey, config.name.c_str());
	if (err == ESP_OK) err = nvs_set_str(nvs, kLookKey, lookName(config.look));
	if (err == ESP_OK) err = nvs_set_u8(nvs, kColourKey, config.colour);
	if (err == ESP_OK) err = nvs_set_str(nvs, kStatusLightKey, brightnessName(config.statusLight));
	if (err == ESP_OK) err = nvs_set_str(nvs, kMuteMeLightKey, brightnessName(config.muteMe));
	if (err == ESP_OK) err = nvs_commit(nvs);
	nvs_close(nvs);
	if (err != ESP_OK) return err;
	ESP_LOGI(kTag, "Name set to %s, LED when Companion does not have it: %s %s, brightness %s and %s",
			 displayName(config).c_str(), lookName(config.look), colourName(config.colour),
			 brightnessName(config.statusLight), brightnessName(config.muteMe));
	const std::lock_guard lock(mutex);
	boxConfig = config;
	changes++;
	return ESP_OK;
}

uint32_t generation() { return changes; }

NetworkConfig network() {
	const std::lock_guard lock(mutex);
	return net;
}

esp_err_t setNetwork(const NetworkConfig &config) {
	nvs_handle_t nvs;
	esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &nvs);
	if (err != ESP_OK) return err;
	err = nvs_set_u8(nvs, kDhcpKey, config.dhcp ? 1 : 0);
	if (err == ESP_OK) err = nvs_set_u32(nvs, kIpKey, config.ip);
	if (err == ESP_OK) err = nvs_set_u32(nvs, kMaskKey, config.mask);
	if (err == ESP_OK) err = nvs_set_u32(nvs, kGatewayKey, config.gateway);
	if (err == ESP_OK) err = nvs_commit(nvs);
	nvs_close(nvs);
	if (err != ESP_OK) return err;
	logNetwork("Box address set, from the next restart", config);
	const std::lock_guard lock(mutex);
	net = config;
	changes++;
	return ESP_OK;
}

esp_err_t resetNetwork() { return setNetwork(NetworkConfig{}); }

esp_err_t resetAll() {
	nvs_handle_t nvs;
	esp_err_t err = nvs_open(kNamespace, NVS_READWRITE, &nvs);
	if (err != ESP_OK) return err;
	err = nvs_erase_all(nvs);
	if (err == ESP_OK) err = nvs_commit(nvs);
	nvs_close(nvs);
	if (err == ESP_OK) ESP_LOGW(kTag, "All settings cleared");
	return err;
}

} // namespace settings
