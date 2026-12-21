#include "ntp.h"

#include <atomic>
#include <sys/time.h>

#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"

namespace ntp {

namespace {

constexpr char kTag[] = "ntp";

std::atomic<bool> synced{false};

void onSync(struct timeval *) {
	if (!synced.exchange(true)) ESP_LOGI(kTag, "Clock set by NTP");
}

} // namespace

esp_err_t start() {
	esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
	config.server_from_dhcp = true; // a server DHCP names goes first
	config.renew_servers_after_new_IP = true;
	config.index_of_first_server = 1;
	config.ip_event_to_renew = IP_EVENT_ETH_GOT_IP;
	config.sync_cb = onSync;
	return esp_netif_sntp_init(&config);
}

int64_t nowMs() {
	if (!synced) return 0;
	timeval now;
	gettimeofday(&now, nullptr);
	return int64_t(now.tv_sec) * 1000 + now.tv_usec / 1000;
}

} // namespace ntp
