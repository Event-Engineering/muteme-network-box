#include "firmware_image.h"

#include <cstring>

namespace firmware_image {

namespace {

// esp_image_header_t (24 bytes), then esp_image_segment_header_t (8), then esp_app_desc_t.
constexpr uint8_t kImageMagic = 0xe9;
constexpr size_t kChipId = 12;
constexpr uint16_t kEsp32S3 = 9;
constexpr size_t kDescription = 32;
constexpr uint32_t kDescriptionMagic = 0xabcd5432;
constexpr size_t kProjectName = kDescription + 48;
constexpr size_t kProjectNameLength = 32;
static_assert(kProjectName + kProjectNameLength == kNeeded, "kNeeded covers the project name");

uint32_t little(const uint8_t *p, size_t bytes) {
	uint32_t value = 0;
	for (size_t i = bytes; i-- > 0;) value = value << 8 | p[i];
	return value;
}

} // namespace

std::string problem(const uint8_t *start, size_t length, const std::string &project) {
	if (length < kNeeded || start[0] != kImageMagic) return "Not a firmware file";
	if (little(start + kChipId, 2) != kEsp32S3) return "Firmware for a different chip";
	if (little(start + kDescription, 4) != kDescriptionMagic) {
		return "Not an app (perhaps bootloader.bin or partitions.bin? Use firmware.bin)";
	}
	const char *name = reinterpret_cast<const char *>(start + kProjectName);
	const std::string found(name, strnlen(name, kProjectNameLength));
	if (found == project) return {};
	if (found.empty()) return "Firmware for something else, not " + project;
	return "Firmware for something else (" + found + "), not " + project;
}

} // namespace firmware_image
