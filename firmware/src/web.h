// The box's web page: status, Companion's address, the log and updates.
#pragma once

#include "esp_err.h"
#include "esp_http_server.h"

namespace web {

esp_err_t start();

// Other web sites cannot add our header, so a page open in someone's browser cannot change the box. Sends
// the error itself and returns false if the header is missing.
bool isFromOurPage(httpd_req_t *request);

} // namespace web
