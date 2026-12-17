#include "web.h"

#include <string>

#include "app.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "ethernet.h"
#include "host_name.h"
#include "log_buffer.h"
#include "settings.h"
#include "status_light.h"
#include "update.h"

namespace web {

namespace {

constexpr char kPage[] = R"(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>MuteMe box</title>
<style>body{font:16px system-ui;margin:2rem auto;max-width:50rem;padding:0 1rem}
pre{background:#111;color:#ddd;padding:1rem;overflow:auto;max-height:60vh;font-size:13px}#status{white-space:pre-line}</style>
<h1>MuteMe box</h1><p id="status">Loading</p><h2>Companion</h2><p><label>Address <input id="companion" placeholder="192.168.1.50"></label>
<button id="save">Save</button> <span id="saved"></span></p>
<h2>Log</h2><pre id="log"></pre>
<h2>Update firmware</h2><p><input type="file" id="file" accept=".bin"> <button id="send">Update</button> <span id="result"></span></p>
<script>
const status = document.getElementById('status'), log = document.getElementById('log')
async function refresh() {
	try {
		const opts = { signal: AbortSignal.timeout(3000) }
		status.textContent = await (await fetch('/status', opts)).text()
		const text = await (await fetch('/log', opts)).text()
		if (text !== log.textContent) {
			const atEnd = log.scrollTop + log.clientHeight >= log.scrollHeight - 5
			log.textContent = text
			if (atEnd) log.scrollTop = log.scrollHeight
		}
	} catch { status.textContent = 'No reply from the box' }
	setTimeout(refresh, 2000)
}
refresh()
const file = document.getElementById('file'), send = document.getElementById('send'), result = document.getElementById('result')
const companion = document.getElementById('companion'), saved = document.getElementById('saved')
fetch('/companion').then(r => r.text()).then(t => { companion.value = t })
document.getElementById('save').onclick = async () => {
	try {
		const reply = await fetch('/companion', { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body: companion.value })
		saved.textContent = await reply.text()
	} catch { saved.textContent = 'Failed: no reply from the box' }
}
send.onclick = async () => {
	if (!file.files[0]) return
	send.disabled = true
	result.textContent = 'Sending, do not unplug'
	try {
		const reply = await fetch('/update', { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body: file.files[0] })
		result.textContent = await reply.text()
	} catch { result.textContent = 'Failed: the connection was lost' }
	send.disabled = false
}
</script></html>)";

esp_err_t sendPage(httpd_req_t *request) {
	httpd_resp_set_type(request, "text/html");
	return httpd_resp_send(request, kPage, sizeof kPage - 1);
}

esp_err_t sendStatus(httpd_req_t *request) {
	const std::string text = std::string(status_light::name(status_light::current())) + ", " + ethernet::address() +
							 "\n" + app::status() +
							 "\nUp " + std::to_string(esp_timer_get_time() / 1000000) + " s, firmware " +
							 esp_app_get_description()->version + " (" +
							 std::string(esp_app_get_elf_sha256_str()).substr(0, 8) + ")";
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_send(request, text.data(), text.size());
}

esp_err_t sendLog(httpd_req_t *request) {
	const std::string text = log_buffer::read();
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_send(request, text.data(), text.size());
}

esp_err_t sendCompanion(httpd_req_t *request) {
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_sendstr(request, settings::companionHost().c_str());
}

esp_err_t saveCompanion(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	char body[128];
	if (request->content_len > sizeof body) {
		return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Too long");
	}
	size_t length = 0;
	while (length < request->content_len) {
		const int got = httpd_req_recv(request, body + length, request->content_len - length);
		if (got <= 0) return ESP_FAIL;
		length += got;
	}
	const auto host = cleanHost(std::string(body, length));
	if (!host) {
		return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Enter an IP address or host name, without a port");
	}
	if (settings::setCompanionHost(*host) != ESP_OK) {
		return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not save");
	}
	return httpd_resp_sendstr(request, "Saved");
}

esp_err_t add(httpd_handle_t server, const char *path, esp_err_t (*handler)(httpd_req_t *),
			  httpd_method_t method = HTTP_GET) {
	httpd_uri_t uri = {};
	uri.uri = path;
	uri.method = method;
	uri.handler = handler;
	return httpd_register_uri_handler(server, &uri);
}

} // namespace

bool isFromOurPage(httpd_req_t *request) {
	if (httpd_req_get_hdr_value_len(request, "X-MuteMe-Box") > 0) return true;
	httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Missing X-MuteMe-Box header");
	return false;
}

esp_err_t start() {
	httpd_handle_t server = nullptr;
	httpd_config_t config = HTTPD_DEFAULT_CONFIG();
	config.stack_size = 8192;
	config.lru_purge_enable = true; // so idle browser connections cannot lock others out
	esp_err_t err = httpd_start(&server, &config);
	if (err == ESP_OK) err = add(server, "/", sendPage);
	if (err == ESP_OK) err = add(server, "/status", sendStatus);
	if (err == ESP_OK) err = add(server, "/log", sendLog);
	if (err == ESP_OK) err = add(server, "/companion", sendCompanion);
	if (err == ESP_OK) err = add(server, "/companion", saveCompanion, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/update", update::handlePost, HTTP_POST);
	return err;
}

} // namespace web
