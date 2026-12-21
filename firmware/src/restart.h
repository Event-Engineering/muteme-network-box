// Restarting on purpose, and why the box last started, for the page.
#pragma once

#include <cstdint>
#include <string>

namespace restart {

enum class Why : uint32_t { Settings = 1, Update, NetworkReset, Page, AllReset };

// Call first thing at start-up, before anything restarts.
void begin();

[[noreturn]] void now(Why why);
// Leaves time for the reply to reach the page.
void soon(Why why);

// Eg "power on" or "the address was changed on the page".
std::string lastReason();

} // namespace restart
