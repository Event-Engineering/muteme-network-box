#include "box_config.h"

#include <cctype>
#include <sstream>
#include <vector>

namespace {

struct Named {
	const char *name;
	uint8_t led;
};
// The MuteMe's seven colours, in the bit order of the LED byte.
const Named kColours[] = {{"red", 0x01},	{"green", 0x02}, {"yellow", 0x03}, {"blue", 0x04},
						  {"purple", 0x05}, {"cyan", 0x06},	 {"white", 0x07}};

std::string trim(const std::string &text) {
	const size_t first = text.find_first_not_of(" \t\r");
	if (first == std::string::npos) return "";
	return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

} // namespace

std::string displayName(const BoxConfig &config) { return config.name.empty() ? "MuteMe box" : config.name; }

std::string hostName(const BoxConfig &config) {
	std::string slug;
	for (const char c : config.name) {
		if (std::isalnum(static_cast<unsigned char>(c))) slug += static_cast<char>(std::tolower(c));
		else if (!slug.empty() && slug.back() != '-') slug += '-';
	}
	while (!slug.empty() && slug.back() == '-') slug.pop_back();
	if (slug.empty() || slug == "muteme-box" || slug == "muteme") return "muteme-box";
	if (slug.rfind("muteme-", 0) != 0) slug = "muteme-" + slug;
	slug.resize(std::min<size_t>(slug.size(), 32));
	while (slug.back() == '-') slug.pop_back();
	return slug;
}

const char *lookName(OfflineLook look) {
	switch (look) {
	case OfflineLook::Steady:
		return "steady";
	case OfflineLook::Flash:
		return "flash";
	default:
		return "off";
	}
}

std::optional<OfflineLook> lookFromName(const std::string &name) {
	if (name == "off") return OfflineLook::Off;
	if (name == "steady") return OfflineLook::Steady;
	if (name == "flash") return OfflineLook::Flash;
	return std::nullopt;
}

const char *colourName(uint8_t led) {
	for (const auto &c : kColours) {
		if (c.led == led) return c.name;
	}
	return "red";
}

std::optional<uint8_t> colourFromName(const std::string &name) {
	for (const auto &c : kColours) {
		if (name == c.name) return c.led;
	}
	return std::nullopt;
}

BoxParse parseBoxForm(const std::string &body) {
	std::vector<std::string> lines;
	std::istringstream stream(body);
	for (std::string line; std::getline(stream, line);) lines.push_back(trim(line));
	lines.resize(5);

	BoxConfig config;
	config.name = lines[0];
	if (config.name.size() > kMaxNameLength) return {std::nullopt, "The name can be up to 32 characters"};
	for (const char c : config.name) {
		if (c < ' ' || c > '~') return {std::nullopt, "The name can only use plain letters, digits and punctuation"};
	}
	const auto look = lookFromName(lines[1]);
	if (!look) return {std::nullopt, "Choose off, steady or flash"};
	config.look = *look;
	const auto colour = colourFromName(lines[2]);
	if (!colour) return {std::nullopt, "Choose one of the MuteMe's colours"};
	config.colour = *colour;
	const auto status = brightnessFromName(lines[3].empty() ? "normal" : lines[3]);
	if (!status) return {std::nullopt, "Choose normal, dim or off for the STATUS light"};
	config.statusLight = *status;
	const auto muteMe = brightnessFromName(lines[4].empty() ? "normal" : lines[4]);
	if (!muteMe || *muteMe == Brightness::Off) return {std::nullopt, "Choose normal or dim for the MuteMe"};
	config.muteMe = *muteMe;
	return {config, ""};
}

std::string formatBoxForm(const BoxConfig &config) {
	return config.name + "\n" + lookName(config.look) + "\n" + colourName(config.colour) + "\n" +
		   brightnessName(config.statusLight) + "\n" + brightnessName(config.muteMe) + "\n";
}

const char *brightnessName(Brightness brightness) {
	switch (brightness) {
	case Brightness::Dim:
		return "dim";
	case Brightness::Off:
		return "off";
	default:
		return "normal";
	}
}

std::optional<Brightness> brightnessFromName(const std::string &name) {
	if (name == "normal") return Brightness::Normal;
	if (name == "dim") return Brightness::Dim;
	if (name == "off") return Brightness::Off;
	return std::nullopt;
}
