#include "update.h"

#include <algorithm>
#include <memory>
#include <string>

#include "esp_app_desc.h"
#include "esp_log.h"
#include "firmware_image.h"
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

// Reads the upload into the update slot. The first chunk is held until it covers the image's description, and
// nothing is written unless that says it is this project's firmware; `reason` then says why.
esp_err_t receive(httpd_req_t *request, esp_ota_handle_t ota, std::string &reason) {
	const auto buffer = std::make_unique<char[]>(kChunk);
	size_t remaining = request->content_len;
	size_t filled = 0;
	bool checked = false;
	int timeouts = 0;
	while (remaining > 0) {
		const int length = httpd_req_recv(request, buffer.get() + filled, std::min(remaining, kChunk - filled));
		if (length == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < kMaxTimeouts) continue;
		if (length <= 0) return ESP_ERR_TIMEOUT;
		timeouts = 0;
		filled += length;
		remaining -= length;
		if (!checked) {
			if (filled < firmware_image::kNeeded && remaining > 0) continue;
			reason = firmware_image::problem(reinterpret_cast<const uint8_t *>(buffer.get()), filled,
											 esp_app_get_description()->project_name);
			if (!reason.empty()) {
				// Read the rest and drop it, so the browser gets the reason rather than a broken connection.
				while (remaining > 0) {
					const int skipped = httpd_req_recv(request, buffer.get(), std::min(remaining, kChunk));
					if (skipped == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < kMaxTimeouts) continue;
					if (skipped <= 0) break;
					remaining -= skipped;
				}
				return ESP_ERR_INVALID_ARG;
			}
			checked = true;
		}
		const esp_err_t err = esp_ota_write(ota, buffer.get(), filled);
		if (err != ESP_OK) return err;
		filled = 0;
	}
	return ESP_OK;
}

esp_err_t install(httpd_req_t *request, std::string &reason) {
	const esp_partition_t *slot = esp_ota_get_next_update_partition(nullptr);
	if (!slot) return ESP_ERR_NOT_FOUND;
	if (request->content_len == 0) {
		reason = "The file is empty";
		return ESP_ERR_INVALID_SIZE;
	}
	if (request->content_len > slot->size) {
		reason = "Too big to be this box's firmware (" + std::to_string(request->content_len / 1024) + " KB; it takes up to " +
				 std::to_string(slot->size / 1024) + " KB)";
		return ESP_ERR_INVALID_SIZE;
	}

	ESP_LOGI(kTag, "Receiving %u bytes into %s", static_cast<unsigned>(request->content_len), slot->label);
	esp_ota_handle_t ota;
	esp_err_t err = esp_ota_begin(slot, OTA_WITH_SEQUENTIAL_WRITES, &ota);
	if (err != ESP_OK) return err;
	err = receive(request, ota, reason);
	if (err != ESP_OK) {
		esp_ota_abort(ota);
		return err;
	}
	err = esp_ota_end(ota); // checks the image is complete and for this chip
	if (err == ESP_OK) err = esp_ota_set_boot_partition(slot);
	return err;
}

} // namespace

size_t room() {
	const esp_partition_t *slot = esp_ota_get_next_update_partition(nullptr);
	return slot ? slot->size : 0;
}

esp_err_t handlePost(httpd_req_t *request) {
	if (!web::isFromOurPage(request)) return ESP_FAIL;

	std::string reason;
	const esp_err_t err = install(request, reason);
	if (err != ESP_OK) {
		if (reason.empty()) reason = std::string("Update failed: ") + esp_err_to_name(err);
		ESP_LOGE(kTag, "Update refused: %s", reason.c_str());
		httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, reason.c_str());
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
