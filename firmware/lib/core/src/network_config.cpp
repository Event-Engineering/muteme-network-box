#include "network_config.h"

#include <sstream>
#include <vector>

std::optional<uint32_t> parseIpv4(const std::string &text) {
	uint32_t ip = 0;
	int parts = 0;
	size_t i = 0;
	while (parts < 4) {
		size_t digits = 0;
		uint32_t part = 0;
		while (i < text.size() && text[i] >= '0' && text[i] <= '9' && digits < 3) {
			part = part * 10 + (text[i++] - '0');
			digits++;
		}
		if (digits == 0 || part > 255) return std::nullopt;
		ip = ip << 8 | part;
		if (++parts < 4) {
			if (i >= text.size() || text[i] != '.') return std::nullopt;
			i++;
		}
	}
	if (i != text.size()) return std::nullopt;
	return ip;
}

std::string formatIpv4(uint32_t ip) {
	return std::to_string(ip >> 24) + "." + std::to_string(ip >> 16 & 0xff) + "." + std::to_string(ip >> 8 & 0xff) +
		   "." + std::to_string(ip & 0xff);
}

namespace {

std::string trim(const std::string &text) {
	const size_t first = text.find_first_not_of(" \t\r");
	if (first == std::string::npos) return "";
	return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

} // namespace

NetworkParse parseNetworkForm(const std::string &body) {
	std::vector<std::string> lines;
	std::istringstream stream(body);
	for (std::string line; std::getline(stream, line);) lines.push_back(trim(line));
	lines.resize(4);

	NetworkConfig config;
	if (lines[0] == "dhcp") return {config, ""};
	if (lines[0] != "static") return {std::nullopt, "Choose DHCP or static"};
	config.dhcp = false;

	const auto ip = parseIpv4(lines[1]);
	const auto mask = parseIpv4(lines[2]);
	if (!ip) return {std::nullopt, "The address must look like 192.168.0.100"};
	if (!mask) return {std::nullopt, "The mask must look like 255.255.255.0"};
	// A mask is ones then zeros, and leaves room for at least two hosts.
	if (*mask == 0 || (~*mask & (~*mask + 1)) != 0 || ~*mask < 3) return {std::nullopt, "That mask is not usable"};
	const uint32_t host = *ip & ~*mask;
	if (host == 0 || host == ~*mask) return {std::nullopt, "That address is the network or broadcast address"};

	uint32_t gateway = 0;
	if (!lines[3].empty()) {
		const auto parsed = parseIpv4(lines[3]);
		if (!parsed) return {std::nullopt, "The gateway must look like 192.168.0.1, or be left empty"};
		if ((*parsed & *mask) != (*ip & *mask) || *parsed == *ip) {
			return {std::nullopt, "The gateway must be another address on the same network"};
		}
		gateway = *parsed;
	}

	config.ip = *ip;
	config.mask = *mask;
	config.gateway = gateway;
	return {config, ""};
}

std::string formatNetworkForm(const NetworkConfig &config) {
	if (config.dhcp) return "dhcp\n\n\n";
	return "static\n" + formatIpv4(config.ip) + "\n" + formatIpv4(config.mask) + "\n" +
		   (config.gateway ? formatIpv4(config.gateway) : "") + "\n";
}
