#include "satellite_codec.h"

#include <cctype>
#include <vector>

namespace satellite {

std::string Message::value(const std::string &key) const {
	const auto it = params.find(key);
	return it == params.end() ? std::string() : it->second.value_or("");
}

Params parseParams(const std::string &body) {
	std::vector<std::string> fragments(1);
	bool quoted = false;
	for (size_t i = 0; i < body.size(); i++) {
		const char c = body[i];
		if (c == '\\') {
			if (++i < body.size()) fragments.back() += body[i];
		} else if (c == '"') {
			quoted = !quoted;
		} else if (c == ' ' && !quoted) {
			fragments.emplace_back();
		} else {
			fragments.back() += c;
		}
	}

	Params params;
	for (const auto &fragment : fragments) {
		const size_t split = fragment.find('=');
		if (split == std::string::npos) {
			if (!fragment.empty()) params[fragment] = std::nullopt;
		} else if (split > 0) {
			params[fragment.substr(0, split)] = fragment.substr(split + 1);
		}
	}
	return params;
}

Message parseLine(const std::string &line) {
	const size_t split = line.find(' ');
	Message message;
	message.command = line.substr(0, split);
	for (char &c : message.command) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	if (split != std::string::npos) message.params = parseParams(line.substr(split + 1));
	return message;
}

std::string quote(const std::string &value) {
	std::string out = "\"";
	for (const char c : value) {
		if (c == '\r' || c == '\n') {
			out += ' ';
			continue;
		}
		if (c == '\\' || c == '"') out += '\\';
		out += c;
	}
	return out + '"';
}

std::optional<muteme::Rgb> parseColour(const std::string &text) {
	if (text.size() != 7 || text[0] != '#') return std::nullopt;
	uint32_t value = 0;
	for (size_t i = 1; i < text.size(); i++) {
		const char c = text[i];
		uint32_t digit;
		if (c >= '0' && c <= '9') digit = c - '0';
		else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
		else return std::nullopt;
		value = value << 4 | digit;
	}
	return muteme::Rgb{static_cast<uint8_t>(value >> 16), static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
}

namespace {
const char kBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
}

std::string base64Encode(const std::string &data) {
	std::string out;
	uint32_t bits = 0;
	int count = 0;
	for (const char c : data) {
		bits = bits << 8 | static_cast<uint8_t>(c);
		count += 8;
		while (count >= 6) {
			count -= 6;
			out += kBase64[bits >> count & 0x3f];
		}
	}
	if (count > 0) out += kBase64[bits << (6 - count) & 0x3f];
	while (out.size() % 4 != 0) out += '=';
	return out;
}

std::optional<std::string> base64Decode(const std::string &text) {
	const std::string alphabet(kBase64);
	std::string out;
	uint32_t bits = 0;
	int count = 0;
	for (const char c : text) {
		if (c == '=') break;
		const size_t digit = alphabet.find(c);
		if (digit == std::string::npos) return std::nullopt;
		bits = bits << 6 | static_cast<uint32_t>(digit);
		count += 6;
		if (count >= 8) {
			count -= 8;
			out += static_cast<char>(bits >> count & 0xff);
		}
	}
	return out;
}

void LineBuffer::push(const char *data, size_t length, const std::function<void(const std::string &)> &onLine) {
	for (size_t i = 0; i < length; i++) {
		const char c = data[i];
		if (c == '\n') {
			if (!skipping_) {
				if (!line_.empty() && line_.back() == '\r') line_.pop_back();
				const std::string line = std::move(line_);
				line_.clear();
				onLine(line);
			}
			skipping_ = false;
			line_.clear();
		} else if (!skipping_) {
			if (line_.size() >= maxLength_) {
				skipping_ = true;
				line_.clear();
			} else {
				line_ += c;
			}
		}
	}
}

void LineBuffer::clear() {
	line_.clear();
	skipping_ = false;
}

} // namespace satellite
