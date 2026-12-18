// Spans of time for the page, eg "3 h 12 min".
#pragma once

#include <cstdint>
#include <string>

inline std::string formatDuration(uint32_t seconds) {
	if (seconds < 60) return std::to_string(seconds) + " s";
	const uint32_t minutes = seconds / 60;
	if (minutes < 60) return std::to_string(minutes) + " min " + std::to_string(seconds % 60) + " s";
	const uint32_t hours = minutes / 60;
	if (hours < 48) return std::to_string(hours) + " h " + std::to_string(minutes % 60) + " min";
	return std::to_string(hours / 24) + " days " + std::to_string(hours % 24) + " h";
}
