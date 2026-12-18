#include "ethernet.h"

#include <atomic>

#include "board.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_eth.h"
#include "esp_eth_mac_w5500.h"
#include "esp_eth_phy_w5500.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "settings.h"
#include "lwip/inet.h"
#include "status_light.h"

namespace ethernet {

namespace {

constexpr char kTag[] = "ethernet";
constexpr spi_host_device_t kSpiHost = SPI2_HOST;
constexpr int kSpiClockHz = 20 * 1000 * 1000;

std::atomic<uint32_t> ipAddress{0};
std::atomic<bool> linkUp{false};
std::atomic<bool> link100{false};
std::atomic<bool> fullDuplex{false};

esp_netif_t *netif = nullptr;
NetworkConfig wantedNet;

esp_netif_ip_info_t ipInfo(uint32_t ip, uint32_t mask, uint32_t gateway) {
	esp_netif_ip_info_t info = {};
	info.ip.addr = htonl(ip);
	info.netmask.addr = htonl(mask);
	info.gw.addr = htonl(gateway);
	return info;
}

void useStatic(uint32_t ip, uint32_t mask, uint32_t gateway) {
	esp_netif_dhcpc_stop(netif);
	const esp_netif_ip_info_t info = ipInfo(ip, mask, gateway);
	esp_err_t err = esp_netif_set_ip_info(netif, &info);
	if (err == ESP_OK && gateway) {
		// Most small networks answer name lookups at the gateway.
		esp_netif_dns_info_t dns = {};
		dns.ip.type = ESP_IPADDR_TYPE_V4;
		dns.ip.u_addr.ip4.addr = htonl(gateway);
		err = esp_netif_set_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns);
	}
	if (err != ESP_OK) ESP_LOGE(kTag, "Could not set the address: %s", esp_err_to_name(err));
}

void onEthEvent(void *, esp_event_base_t, int32_t id, void *data) {
	switch (id) {
	case ETHERNET_EVENT_CONNECTED: {
		const esp_eth_handle_t eth = *static_cast<esp_eth_handle_t *>(data);
		eth_speed_t speed = ETH_SPEED_10M;
		eth_duplex_t duplex = ETH_DUPLEX_HALF;
		esp_eth_ioctl(eth, ETH_CMD_G_SPEED, &speed);
		esp_eth_ioctl(eth, ETH_CMD_G_DUPLEX_MODE, &duplex);
		link100 = speed == ETH_SPEED_100M;
		fullDuplex = duplex == ETH_DUPLEX_FULL;
		linkUp = true;
		ESP_LOGI(kTag, "Link up (%s Mbit/s, %s duplex), waiting for an address", link100 ? "100" : "10",
				 fullDuplex ? "full" : "half");
		status_light::show(status_light::Status::NoAddress);
		break;
	}
	case ETHERNET_EVENT_DISCONNECTED:
		ESP_LOGW(kTag, "Link down");
		linkUp = false;
		ipAddress = 0;
		status_light::show(status_light::Status::NoLink);
		break;
	default:
		break;
	}
}

void onIpEvent(void *, esp_event_base_t, int32_t id, void *data) {
	if (id == IP_EVENT_ETH_GOT_IP) {
		const auto &ip = static_cast<ip_event_got_ip_t *>(data)->ip_info;
		ESP_LOGI(kTag, "Address " IPSTR " mask " IPSTR " gateway " IPSTR, IP2STR(&ip.ip), IP2STR(&ip.netmask),
				 IP2STR(&ip.gw));
		ipAddress = ip.ip.addr;
		status_light::show(status_light::Status::Online);
		if (wantedNet.dhcp && isSelfAssigned(ntohl(ip.ip.addr))) {
			ESP_LOGW(kTag, "No answer from DHCP, so this is self-assigned. Still asking");
		}
	} else if (id == IP_EVENT_ETH_LOST_IP) {
		ESP_LOGW(kTag, "Lost the address");
		ipAddress = 0;
		status_light::show(status_light::Status::NoAddress);
	}
}

} // namespace

esp_err_t start(const NetworkConfig &wanted) {
	wantedNet = wanted;
	ESP_RETURN_ON_ERROR(esp_event_handler_register(ETH_EVENT, ESP_EVENT_ANY_ID, onEthEvent, nullptr), kTag, "events");
	ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, onIpEvent, nullptr), kTag, "events");

	// The driver installs its own handler for the interrupt pin, but not the shared service.
	ESP_RETURN_ON_ERROR(gpio_install_isr_service(0), kTag, "GPIO interrupts");

	spi_bus_config_t bus = {};
	bus.mosi_io_num = board::kEthMosi;
	bus.miso_io_num = board::kEthMiso;
	bus.sclk_io_num = board::kEthSclk;
	bus.quadwp_io_num = -1;
	bus.quadhd_io_num = -1;
	ESP_RETURN_ON_ERROR(spi_bus_initialize(kSpiHost, &bus, SPI_DMA_CH_AUTO), kTag, "SPI bus");

	spi_device_interface_config_t device = {};
	device.mode = 0;
	device.clock_speed_hz = kSpiClockHz;
	device.spics_io_num = board::kEthCs;
	device.queue_size = 20;

	eth_w5500_config_t w5500 = ETH_W5500_DEFAULT_CONFIG(kSpiHost, &device);
	w5500.base.int_gpio_num = board::kEthInt;

	eth_mac_config_t macConfig = ETH_MAC_DEFAULT_CONFIG();
	macConfig.rx_task_stack_size = 4096;
	eth_phy_config_t phyConfig = ETH_PHY_DEFAULT_CONFIG();
	phyConfig.reset_gpio_num = board::kEthReset;

	esp_eth_mac_t *mac = esp_eth_mac_new_w5500(&w5500, &macConfig);
	esp_eth_phy_t *phy = esp_eth_phy_new_w5500(&phyConfig);
	ESP_RETURN_ON_FALSE(mac && phy, ESP_FAIL, kTag, "W5500 driver");

	esp_eth_handle_t eth = nullptr;
	esp_eth_config_t config = ETH_DEFAULT_CONFIG(mac, phy);
	ESP_RETURN_ON_ERROR(esp_eth_driver_install(&config, &eth), kTag, "W5500 not responding");

	// Use the ESP32's own address, so it is unique and stays the same whatever the W5500 holds.
	uint8_t address[6];
	ESP_RETURN_ON_ERROR(esp_read_mac(address, ESP_MAC_ETH), kTag, "MAC address");
	ESP_RETURN_ON_ERROR(esp_eth_ioctl(eth, ETH_CMD_S_MAC_ADDR, address), kTag, "MAC address");
	ESP_LOGI(kTag, "W5500 found, MAC " MACSTR, MAC2STR(address));

	esp_netif_config_t netifConfig = ESP_NETIF_DEFAULT_ETH();
	netif = esp_netif_new(&netifConfig);
	const std::string hostname = hostName(settings::box());
	esp_netif_set_hostname(netif, hostname.c_str());
	ESP_LOGI(kTag, "Host name %s", hostname.c_str());
	ESP_RETURN_ON_ERROR(esp_netif_attach(netif, esp_eth_new_netif_glue(eth)), kTag, "network interface");

	if (!wantedNet.dhcp) {
		ESP_LOGI(kTag, "Static address %s", formatIpv4(wantedNet.ip).c_str());
		useStatic(wantedNet.ip, wantedNet.mask, wantedNet.gateway);
	}

	status_light::show(status_light::Status::NoLink);
	return esp_eth_start(eth);
}

Details details() {
	Details d;
	d.link = !linkUp ? "no link" : std::string(link100 ? "100" : "10") + " Mbit/s, " + (fullDuplex ? "full" : "half") + " duplex";
	uint8_t mac[6] = {};
	esp_read_mac(mac, ESP_MAC_ETH);
	char text[18];
	snprintf(text, sizeof text, MACSTR, MAC2STR(mac));
	d.mac = text;
	if (!netif) return d;
	const char *host = nullptr;
	if (esp_netif_get_hostname(netif, &host) == ESP_OK && host) d.hostName = host;
	d.address = address();
	if (d.address.empty()) return d;
	esp_netif_ip_info_t info = {};
	if (esp_netif_get_ip_info(netif, &info) == ESP_OK) {
		snprintf(text, sizeof text, IPSTR, IP2STR(&info.netmask));
		d.mask = text;
		if (info.gw.addr) {
			snprintf(text, sizeof text, IPSTR, IP2STR(&info.gw));
			d.gateway = text;
		}
	}
	if (!wantedNet.dhcp) {
		d.how = "static";
	} else {
		d.how = isSelfAssigned(ntohl(ipAddress.load())) ? "self-assigned: no answer from DHCP" : "DHCP";
	}
	return d;
}

std::string address() {
	const esp_ip4_addr_t ip = {ipAddress.load()};
	if (ip.addr == 0) return "";
	char text[16];
	snprintf(text, sizeof text, IPSTR, IP2STR(&ip));
	return text;
}

} // namespace ethernet
