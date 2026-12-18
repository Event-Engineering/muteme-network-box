#include "update.h"

#include <algorithm>
#include <memory>

#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "restart.h"
#include "web.h"

namespace update {

namespace {

constexpr char kTag[] = "update";
constexpr size_t kChunk = 4096;
constexpr int kMaxTimeouts = 3;

esp_err_t receive(httpd_req_t *request, esp_ota_handle_t ota) {
	const auto buffer = std::make_unique<char[]>(kChunk);
	size_t remaining = request->content_len;
	int timeouts = 0;
	while (remaining > 0) {
		const int length = httpd_req_recv(request, buffer.get(), std::min(remaining, kChunk));
		if (length == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < kMaxTimeouts) continue;
		if (length <= 0) return ESP_ERR_TIMEOUT;
		timeouts = 0;
		const esp_err_t err = esp_ota_write(ota, buffer.get(), length);
		if (err != ESP_OK) return err;
		remaining -= length;
	}
	return ESP_OK;
}

esp_err_t install(httpd_req_t *request) {
	const esp_partition_t *slot = esp_ota_get_next_update_partition(nullptr);
	if (!slot) return ESP_ERR_NOT_FOUND;
	if (request->content_len == 0 || request->content_len > slot->size) return ESP_ERR_INVALID_SIZE;

	ESP_LOGI(kTag, "Receiving %u bytes into %s", static_cast<unsigned>(request->content_len), slot->label);
	esp_ota_handle_t ota;
	esp_err_t err = esp_ota_begin(slot, OTA_WITH_SEQUENTIAL_WRITES, &ota);
	if (err != ESP_OK) return err;
	err = receive(request, ota);
	if (err != ESP_OK) {
		esp_ota_abort(ota);
		return err;
	}
	err = esp_ota_end(ota); // checks the image is complete and for this chip
	if (err == ESP_OK) err = esp_ota_set_boot_partition(slot);
	return err;
}

} // namespace

esp_err_t handlePost(httpd_req_t *request) {
	if (!web::isFromOurPage(request)) return ESP_FAIL;

	const esp_err_t err = install(request);
	if (err != ESP_OK) {
		ESP_LOGE(kTag, "Update failed: %s", esp_err_to_name(err));
		httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err));
		return ESP_FAIL; // close the connection, as some of the upload may be unread
	}

	ESP_LOGI(kTag, "Update installed, restarting");
	httpd_resp_sendstr(request, "Installed, restarting\n");
	vTaskDelay(pdMS_TO_TICKS(500));
	restart::now(restart::Why::Update);
}

void confirm() {
	esp_ota_img_states_t state;
	if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK) return;
	if (state != ESP_OTA_IMG_PENDING_VERIFY) return;
	const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
	ESP_LOGI(kTag, "Keeping this firmware: %s", esp_err_to_name(err));
}

} // namespace update
