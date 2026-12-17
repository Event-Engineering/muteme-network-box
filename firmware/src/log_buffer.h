// Keeps the most recent log text so the web page can show it. Once the MuteMe is on the USB port, this
// is the only way to read the logs.
#pragma once

#include <string>

namespace log_buffer {

// Start capturing. Logs still go to the console too.
void start();

std::string read();

} // namespace log_buffer
