#pragma once

#include <optional>
#include <string>

// Tidy an address typed into the settings page: an IP address or host name, with spaces around it removed.
// Empty is allowed and means "not set". Returns nothing if it can't be an address.
std::optional<std::string> cleanHost(const std::string &text);
