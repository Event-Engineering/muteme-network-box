// The time of day, from NTP when the network has it. Only the log uses it: the page puts real times on the log's
// lines, from this if it is set, otherwise from the browser's clock.
#pragma once

#include <cstdint>

#include "esp_err.h"

namespace ntp {

// Asks the NTP server DHCP names, then pool.ntp.org, and keeps asking. Before the network starts.
esp_err_t start();

// Milliseconds since 1970 (UTC), or 0 if NTP hasn't answered yet.
int64_t nowMs();

} // namespace ntp
