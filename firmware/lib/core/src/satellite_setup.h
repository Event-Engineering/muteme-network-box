// Companion's Surfaces > Discover list sets up a satellite by POSTing {"host": "...", "port": 16622} to
// /api/config, as for the Companion Satellite app. Only the host is kept: the box always uses port 16622.
#pragma once

#include <string>

struct SetupParse {
	std::string host; // as cleanHost() leaves it; valid only when error is empty
	std::string error;
};
SetupParse parseSetupRequest(const std::string &json);

// The reply to GET /api/config.
std::string formatSetupConfig(const std::string &host);
