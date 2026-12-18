// The box's own settings from the page: its name, and what the MuteMe shows when Companion doesn't have it.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

enum class OfflineLook { Off, Steady, Flash };
// For a box in a dark room. The MuteMe can't be off: Companion decides whether it's lit.
enum class Brightness { Normal, Dim, Off };

struct BoxConfig {
	std::string name; // empty: "MuteMe box"
	OfflineLook look = OfflineLook::Off;
	uint8_t colour = 0x01; // LED bits, muteme.h; red unless chosen
	Brightness statusLight = Brightness::Normal;
	Brightness muteMe = Brightness::Normal; // Normal or Dim
};

constexpr size_t kMaxNameLength = 32;

// What Companion and the page call it.
std::string displayName(const BoxConfig &config);
// For the network, eg "muteme-stage-left". Letters, digits and dashes only.
std::string hostName(const BoxConfig &config);

// From the page's lines: name, look ("off", "steady" or "flash"), colour ("red", "green", ...), then the
// status light's and the MuteMe's brightness ("normal", "dim", or "off" for the status light only). Missing
// brightness lines mean normal.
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
const char *brightnessName(Brightness brightness);
std::optional<Brightness> brightnessFromName(const std::string &name);
std::optional<uint8_t> colourFromName(const std::string &name);
