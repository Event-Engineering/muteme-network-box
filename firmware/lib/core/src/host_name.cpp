#include "host_name.h"

#include <cctype>

#include "network_config.h"

std::optional<std::string> cleanHost(const std::string &text) {
	constexpr char kSpace[] = " \t\r\n";
	const size_t first = text.find_first_not_of(kSpace);
	if (first == std::string::npos) return "";
	const std::string host = text.substr(first, text.find_last_not_of(kSpace) - first + 1);
	if (host.size() > 63) return std::nullopt;
	for (const char c : host) {
		if (!std::isalnum(static_cast<unsigned char>(c)) && c != '.' && c != '-') return std::nullopt;
	}
	return host;
}

namespace {

// "muteme-box-2" to "muteme-box". When two boxes have the same name, Bonjour renames the later one by
// adding a number, or by counting up the number it already ends with.
std::string withoutNumber(const std::string &name) {
	const size_t dash = name.rfind('-');
	if (dash == std::string::npos || dash == 0 || dash + 1 == name.size()) return name;
	if (name.find_first_not_of("0123456789", dash + 1) != std::string::npos) return name;
	return name.substr(0, dash);
}

} // namespace

bool isOwnHost(const std::string &header, const std::string &hostName) {
	std::string host = header;
	const size_t colon = host.rfind(':');
	if (colon != std::string::npos && host.find_first_not_of("0123456789", colon + 1) == std::string::npos) {
		host.resize(colon);
	}
	if (!host.empty() && host.back() == '.') host.pop_back();
	for (char &c : host) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	if (parseIpv4(host).has_value()) return true;
	const std::string local = ".local";
	if (host.size() > local.size() && host.compare(host.size() - local.size(), local.size(), local) == 0) {
		host.resize(host.size() - local.size());
	}
	return !host.empty() && withoutNumber(host) == withoutNumber(hostName);
}
