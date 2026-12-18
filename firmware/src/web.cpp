#include "web.h"

#include <string>

#include "app.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "ethernet.h"
#include "host_name.h"
#include "network_config.h"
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
<h1 id="name">MuteMe box</h1><p id="status">Loading</p><p><button id="identify">Identify</button>
<small>Flashes the MuteMe and the STATUS light for 10 s.</small></p>
<h2>This box</h2>
<p><label>Name <input id="boxname" maxlength="32" placeholder="MuteMe box"></label></p>
<p><label>When Companion doesn't have it, the MuteMe is <select id="look"><option value="off">off</option>
<option value="steady">steady</option><option value="flash">flashing</option></select></label>
<select id="colour"><option>red</option><option>green</option><option>yellow</option><option>blue</option>
<option>purple</option><option>cyan</option><option>white</option></select></p>
<p><button id="savebox">Save</button> <span id="boxsaved"></span></p><h2>Companion</h2><p><label>Address <input id="companion" placeholder="192.168.1.50"></label>
<button id="save">Save</button> <span id="saved"></span></p>
<h2>Box address</h2>
<p><label>Address from <select id="mode"><option value="dhcp">DHCP</option><option value="static">Static</option></select></label></p>
<p id="fixed"><label>Address <input id="ip" placeholder="192.168.0.100"></label>
<label>Mask <input id="mask" placeholder="255.255.255.0"></label>
<label>Gateway <input id="gateway" placeholder="optional"></label></p>
<p><button id="apply">Save and restart</button> <span id="applied"></span></p>
<p><small>With DHCP and no answer for 30 s, the box uses 192.168.0.100. To reset to DHCP, hold the MuteMe
for 10 s within 30 s of it lighting up after power-up, or hold BOOT for 5 s.</small></p>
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
const post = (path, body) => fetch(path, { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body })
const boxname = document.getElementById('boxname'), look = document.getElementById('look'), colour = document.getElementById('colour')
const boxsaved = document.getElementById('boxsaved'), heading = document.getElementById('name')
const showName = () => { heading.textContent = document.title = boxname.value || 'MuteMe box'; colour.hidden = look.value === 'off' }
look.onchange = showName
fetch('/box').then(r => r.text()).then(t => {
	const lines = t.split('\n')
	boxname.value = lines[0]
	look.value = lines[1]
	colour.value = lines[2]
	showName()
})
document.getElementById('savebox').onclick = async () => {
	try {
		const reply = await post('/box', [boxname.value, look.value, colour.value].join('\n'))
		boxsaved.textContent = await reply.text()
		if (reply.ok) showName()
	} catch { boxsaved.textContent = 'Failed: no reply from the box' }
}
document.getElementById('identify').onclick = () => post('/identify', '').catch(() => {})
const companion = document.getElementById('companion'), saved = document.getElementById('saved')
fetch('/companion').then(r => r.text()).then(t => { companion.value = t })
document.getElementById('save').onclick = async () => {
	try {
		const reply = await fetch('/companion', { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body: companion.value })
		saved.textContent = await reply.text()
	} catch { saved.textContent = 'Failed: no reply from the box' }
}
const mode = document.getElementById('mode'), fixed = document.getElementById('fixed'), applied = document.getElementById('applied')
const fields = ['ip', 'mask', 'gateway'].map(id => document.getElementById(id))
const showFixed = () => { fixed.hidden = mode.value !== 'static' }
mode.onchange = showFixed
fetch('/network').then(r => r.text()).then(t => {
	const lines = t.split('\n')
	mode.value = lines[0]
	fields.forEach((f, i) => { f.value = lines[i + 1] || '' })
	showFixed()
})
document.getElementById('apply').onclick = async () => {
	const body = [mode.value, ...fields.map(f => f.value)].join('\n')
	try {
		const reply = await fetch('/network', { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body })
		applied.textContent = await reply.text()
	} catch { applied.textContent = 'Failed: no reply from the box' }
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
	ethernet::notePageUse(); // the open page asks every 2 s
	const std::string text = std::string(status_light::name(status_light::current())) + ", " + ethernet::describe() +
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

// Returns false, having replied, if the body can't be read.
bool readBody(httpd_req_t *request, std::string &body) {
	constexpr size_t kMax = 256;
	if (request->content_len > kMax) {
		httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Too long");
		return false;
	}
	body.resize(request->content_len);
	size_t length = 0;
	while (length < body.size()) {
		const int got = httpd_req_recv(request, body.data() + length, body.size() - length);
		if (got <= 0) return false;
		length += got;
	}
	return true;
}

void restartSoon() {
	esp_timer_create_args_t timer = {};
	timer.callback = [](void *) { esp_restart(); };
	timer.name = "restart";
	esp_timer_handle_t handle;
	if (esp_timer_create(&timer, &handle) == ESP_OK) esp_timer_start_once(handle, 1000 * 1000);
}

esp_err_t sendBox(httpd_req_t *request) {
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_sendstr(request, formatBoxForm(settings::box()).c_str());
}

esp_err_t saveBox(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	std::string body;
	if (!readBody(request, body)) return ESP_FAIL;
	const BoxParse parsed = parseBoxForm(body);
	if (!parsed.config) return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, parsed.error.c_str());
	if (settings::setBox(*parsed.config) != ESP_OK) {
		return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not save");
	}
	return httpd_resp_sendstr(request, "Saved. The network host name changes at the next restart.");
}

esp_err_t startIdentify(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	app::identify();
	return httpd_resp_sendstr(request, "Identifying");
}

esp_err_t sendNetwork(httpd_req_t *request) {
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_sendstr(request, formatNetworkForm(settings::network()).c_str());
}

esp_err_t saveNetwork(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	std::string body;
	if (!readBody(request, body)) return ESP_FAIL;
	const NetworkParse parsed = parseNetworkForm(body);
	if (!parsed.config) return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, parsed.error.c_str());
	if (settings::setNetwork(*parsed.config) != ESP_OK) {
		return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not save");
	}
	const std::string reply = parsed.config->dhcp
								  ? "Saved, restarting. Find the box at its new DHCP address, or 192.168.0.100 if none."
								  : "Saved, restarting at http://" + formatIpv4(parsed.config->ip) + "/";
	httpd_resp_sendstr(request, reply.c_str());
	restartSoon();
	return ESP_OK;
}

esp_err_t saveCompanion(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	std::string body;
	if (!readBody(request, body)) return ESP_FAIL;
	const auto host = cleanHost(body);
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
	config.max_uri_handlers = 16;
	config.lru_purge_enable = true; // so idle browser connections cannot lock others out
	esp_err_t err = httpd_start(&server, &config);
	if (err == ESP_OK) err = add(server, "/", sendPage);
	if (err == ESP_OK) err = add(server, "/status", sendStatus);
	if (err == ESP_OK) err = add(server, "/log", sendLog);
	if (err == ESP_OK) err = add(server, "/companion", sendCompanion);
	if (err == ESP_OK) err = add(server, "/companion", saveCompanion, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/box", sendBox);
	if (err == ESP_OK) err = add(server, "/box", saveBox, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/identify", startIdentify, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/network", sendNetwork);
	if (err == ESP_OK) err = add(server, "/network", saveNetwork, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/update", update::handlePost, HTTP_POST);
	return err;
}

} // namespace web
