#include "satellite_setup.h"

#include <cctype>
#include <optional>

#include "host_name.h"

namespace {

size_t skipSpace(const std::string &text, size_t at) {
	while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at]))) at++;
	return at;
}

// The value after "key": in a flat JSON object, as raw text for a number, or unescaped for a string.
// Good enough for the one small object Companion sends; nested objects are not looked into.
std::optional<std::string> valueOf(const std::string &json, const std::string &key, bool &isString) {
	const std::string quoted = "\"" + key + "\"";
	size_t at = json.find(quoted);
	if (at == std::string::npos) return std::nullopt;
	at = skipSpace(json, at + quoted.size());
	if (at >= json.size() || json[at] != ':') return std::nullopt;
	at = skipSpace(json, at + 1);
	if (at >= json.size()) return std::nullopt;
	isString = json[at] == '"';
	std::string value;
	if (!isString) {
		while (at < json.size() && json[at] != ',' && json[at] != '}' && !std::isspace(static_cast<unsigned char>(json[at]))) {
			value += json[at++];
		}
		return value;
	}
	for (at++; at < json.size(); at++) {
		char c = json[at];
		if (c == '"') return value;
		if (c == '\\') {
			if (++at >= json.size()) return std::nullopt;
			c = json[at];
			if (c != '"' && c != '\\' && c != '/') return std::nullopt; // no host needs other escapes
		}
		value += c;
	}
	return std::nullopt; // unterminated
}

std::string escape(const std::string &text) {
	std::string out;
	for (const char c : text) {
		if (c == '"' || c == '\\') out += '\\';
		out += c;
	}
	return out;
}

} // namespace

SetupParse parseSetupRequest(const std::string &json) {
	bool isString = false;
	const auto host = valueOf(json, "host", isString);
	if (!host || !isString) return {"", "Invalid host"};
	const auto clean = cleanHost(*host);
	if (!clean || clean->empty()) return {"", "Invalid host"};
	const auto port = valueOf(json, "port", isString);
	if (port && *port != "16622") return {"", "Only port 16622 is supported"};
	return {*clean, ""};
}

std::string formatSetupConfig(const std::string &host) {
	return "{\"host\":\"" + escape(host) + "\",\"port\":16622,\"protocol\":\"tcp\"}";
}
