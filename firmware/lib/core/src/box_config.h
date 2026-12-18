// The box's own settings from the page: its name, and what the MuteMe shows when Companion doesn't have it.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

enum class OfflineLook { Off, Steady, Flash };

struct BoxConfig {
	std::string name; // empty: "MuteMe box"
	OfflineLook look = OfflineLook::Off;
	uint8_t colour = 0x01; // LED bits, muteme.h; red unless chosen
};

constexpr size_t kMaxNameLength = 32;

// What Companion and the page call it.
std::string displayName(const BoxConfig &config);
// For the network, eg "muteme-stage-left". Letters, digits and dashes only.
std::string hostName(const BoxConfig &config);

// From the page's three lines: name, look ("off", "steady" or "flash") and colour ("red", "green", ...).
struct BoxParse {
	std::optional<BoxConfig> config;
	std::string error;
};
BoxParse parseBoxForm(const std::string &body);
std::string formatBoxForm(const BoxConfig &config);

// For saving.
const char *lookName(OfflineLook look);
std::optional<OfflineLook> lookFromName(const std::string &name);
const char *colourName(uint8_t led);
std::optional<uint8_t> colourFromName(const std::string &name);
