// Firmware updates over the network: POST the .bin to /update.
#pragma once

#include <cstddef>

#include "esp_err.h"
#include "esp_http_server.h"

namespace update {

// The most an update can be, in bytes, for the page to check before sending.
size_t room();

esp_err_t handlePost(httpd_req_t *request);

// Keep this firmware. Until this is called, a restart after an update goes back to the previous one, so
// call it once the box can be updated again.
void confirm();

} // namespace update
