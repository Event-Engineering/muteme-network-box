// Firmware updates over the network: POST the .bin to /update.
#pragma once

#include "esp_err.h"
#include "esp_http_server.h"

namespace update {

esp_err_t handlePost(httpd_req_t *request);

// Keep this firmware. Until this is called, a restart after an update goes back to the previous one, so
// call it once the box can be updated again.
void confirm();

} // namespace update
