// The box's own address settings, and checking what was typed into the page.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

struct NetworkConfig {
	bool dhcp = true;
	// Static only. Host byte order, so 192.168.0.1 is 0xc0a80001. A gateway of 0 means none.
	uint32_t ip = 0;
	uint32_t mask = 0;
	uint32_t gateway = 0;
};

// 169.254.x.x: an address the box gave itself because DHCP didn't answer. Host byte order.
constexpr bool isSelfAssigned(uint32_t ip) { return (ip & 0xffff0000) == 0xa9fe0000; }

std::optional<uint32_t> parseIpv4(const std::string &text);
std::string formatIpv4(uint32_t ip);

// From the page's four lines: mode ("dhcp" or "static"), address, mask, gateway.
// Returns the reason if it can't be used.
struct NetworkParse {
	std::optional<NetworkConfig> config;
	std::string error;
};
NetworkParse parseNetworkForm(const std::string &body);
std::string formatNetworkForm(const NetworkConfig &config);
