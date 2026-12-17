// Companion Satellite API line format. Follows satellite-protocol/lib/codec.ts in bitfocus/companion;
// the tests include that project's conformance cases.
#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "muteme.h"

namespace satellite {

// A parameter given without a value ("OK") has no value here.
using Params = std::map<std::string, std::optional<std::string>>;

struct Message {
	std::string command; // upper-cased
	Params params;

	bool has(const std::string &key) const { return params.count(key) != 0; }
	// The value, or an empty string if it is missing or has no value.
	std::string value(const std::string &key) const;
};

Params parseParams(const std::string &body);
Message parseLine(const std::string &line);

// Quote a value for sending. Line breaks cannot be sent, so they become spaces.
std::string quote(const std::string &value);

// "#rrggbb", which is what COLORS=hex gets.
std::optional<muteme::Rgb> parseColour(const std::string &text);

std::string base64Encode(const std::string &data);
std::optional<std::string> base64Decode(const std::string &text);

// Splits received data into lines. A line that is too long is dropped and the next one is read normally.
class LineBuffer {
public:
	explicit LineBuffer(size_t maxLength) : maxLength_(maxLength) {}

	void push(const char *data, size_t length, const std::function<void(const std::string &)> &onLine);
	void clear();

private:
	size_t maxLength_;
	std::string line_;
	bool skipping_ = false;
};

} // namespace satellite
