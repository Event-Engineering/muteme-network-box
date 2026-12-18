#pragma once

#include <optional>
#include <string>

// Tidy an address typed into the settings page: an IP address or host name, with spaces around it removed.
// Empty is allowed and means "not set". Returns nothing if it can't be an address.
std::optional<std::string> cleanHost(const std::string &text);

// Whether a request's Host header names this box: any IPv4 address, its host name, or that with ".local", with
// or without a port. The page refuses others, because a web site can point a name of its own at the box's
// address and then use the page as if it were the box's (DNS rebinding). It can't do that with a bare address.
bool isOwnHost(const std::string &header, const std::string &hostName);
