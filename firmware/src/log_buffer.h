// Keeps the most recent log text so the web page can show it. Once the MuteMe is on the USB port, this
// is the only way to read the logs.
#pragma once

#include <cstddef>
#include <string>

namespace log_buffer {

// Start capturing. Logs still go to the console too.
void start();

// The text written since position `from` (as much of it as is still kept), and the position to ask from next
// time. A `from` past the end, as after a restart, gets everything kept.
std::string read(size_t from, size_t &next);

} // namespace log_buffer
