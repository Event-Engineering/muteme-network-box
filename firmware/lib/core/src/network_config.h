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

constexpr uint32_t kFallbackIp = 0xc0a80064;   // 192.168.0.100
constexpr uint32_t kFallbackMask = 0xffffff00; // /24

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
