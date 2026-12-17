#include "host_name.h"

#include <cctype>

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
