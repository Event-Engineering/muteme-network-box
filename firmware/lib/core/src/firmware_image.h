// Checks the start of an uploaded firmware image before any of it is written, so the box only installs its
// own firmware. ESP-IDF's own checks (checksum, chip) would pass any ESP32-S3 app, such as a Waveshare demo,
// and the box could then be stuck on it until flashed over USB.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace firmware_image {

// Bytes needed from the start of the image: the image header, the first segment's header and the app
// description up to the end of the project name.
constexpr size_t kNeeded = 112;

// Empty if the image is an app for the ESP32-S3 built from `project`; otherwise why not, for the page.
std::string problem(const uint8_t *start, size_t length, const std::string &project);

} // namespace firmware_image
