#include "bonjour.h"

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "box_config.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mdns.h"
#include "settings.h"

namespace bonjour {

namespace {

constexpr char kTag[] = "bonjour";

// What the Companion Satellite app announces, so Companion's Surfaces > Discover list offers to set the box
// up. Companion 5.2 browses the first; older ones only the second, which is longer than mDNS allows but works.
constexpr const char *kSatelliteTypes[] = {"_comp-sat-app", "_companion-satellite"};

// What Companion announces for its Satellite TCP port: 5.2 and later, then older ones.
constexpr const char *kCompanionTypes[] = {"_comp-sat-tcp", "_companion-satellite-tcp"};
constexpr uint32_t kQueryMs = 2000;
constexpr int64_t kFreshUs = 5 * 1000 * 1000;

std::mutex foundMutex;
std::vector<std::pair<std::string, std::string>> found; // name, IPv4 address
std::atomic<bool> searching{false};
std::atomic<int64_t> searchedAtUs{INT64_MIN / 2};

void search(void *) {
	std::vector<std::pair<std::string, std::string>> results;
	for (const char *type : kCompanionTypes) {
		mdns_result_t *list = nullptr;
		const esp_err_t err = mdns_query_ptr(type, "_tcp", kQueryMs, 8, &list);
		if (err != ESP_OK) {
			ESP_LOGW(kTag, "Looking for %s failed: %s", type, esp_err_to_name(err));
			continue;
		}
		for (const mdns_result_t *r = list; r; r = r->next) {
			const char *name = r->instance_name ? r->instance_name : "Companion";
			ESP_LOGI(kTag, "%s: %s on %s, %s", type, name, r->hostname ? r->hostname : "?", r->addr ? "with address" : "no address");
			std::vector<esp_ip4_addr_t> ips;
			for (const mdns_ip_addr_t *a = r->addr; a; a = a->next) {
				if (a->addr.type == ESP_IPADDR_TYPE_V4) ips.push_back(a->addr.u_addr.ip4);
			}
			// The answer may leave the address out; then ask for the host's.
			esp_ip4_addr_t asked = {};
			if (ips.empty() && r->hostname && mdns_query_a(r->hostname, kQueryMs, &asked) == ESP_OK) ips.push_back(asked);
			for (const esp_ip4_addr_t &address : ips) {
				char ip[16];
				snprintf(ip, sizeof ip, IPSTR, IP2STR(&address));
				bool seen = false;
				for (const auto &f : results) seen |= f.second == ip;
				if (!seen) results.emplace_back(name, ip);
			}
		}
		mdns_query_results_free(list);
	}
	ESP_LOGI(kTag, "Found %u Companion(s)", static_cast<unsigned>(results.size()));
	{
		const std::lock_guard lock(foundMutex);
		found = std::move(results);
	}
	searchedAtUs = esp_timer_get_time();
	searching = false;
	vTaskDelete(nullptr);
}

} // namespace

esp_err_t start() {
	ESP_RETURN_ON_ERROR(mdns_init(), kTag, "mDNS");
	const BoxConfig box = settings::box();
	const std::string host = hostName(box);
	ESP_RETURN_ON_ERROR(mdns_hostname_set(host.c_str()), kTag, "host name");
	ESP_RETURN_ON_ERROR(mdns_instance_name_set(displayName(box).c_str()), kTag, "name");
	ESP_RETURN_ON_ERROR(mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0), kTag, "web page");
	for (const char *type : kSatelliteTypes) {
		// Companion only offers Setup when this says the REST API (on the web page's port) is on.
		mdns_txt_item_t txt[] = {{"restEnabled", "true"}};
		ESP_RETURN_ON_ERROR(mdns_service_add(nullptr, type, "_tcp", 80, txt, 1), kTag, "%s", type);
	}
	ESP_LOGI(kTag, "Announcing %s.local", host.c_str());
	return ESP_OK;
}

void update() {
	const std::string name = displayName(settings::box());
	mdns_instance_name_set(name.c_str());
	mdns_service_instance_name_set("_http", "_tcp", name.c_str());
	for (const char *type : kSatelliteTypes) mdns_service_instance_name_set(type, "_tcp", name.c_str());
}

std::string companions() {
	if (!searching && esp_timer_get_time() - searchedAtUs > kFreshUs) {
		searching = true;
		if (xTaskCreate(search, "find", 4096, nullptr, 3, nullptr) != pdPASS) searching = false;
	}
	std::string text = searching ? "searching\n" : "done\n";
	const std::lock_guard lock(foundMutex);
	for (const auto &[name, ip] : found) text += name + "\t" + ip + "\n";
	return text;
}

} // namespace bonjour
