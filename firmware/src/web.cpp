#include "web.h"

#include <cstdint>
#include <cstdlib>
#include <string>

#include "app.h"
#include "bonjour.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "ethernet.h"
#include "host_name.h"
#include "network_config.h"
#include "duration.h"
#include "log_buffer.h"
#include "restart.h"
#include "satellite_setup.h"
#include "settings.h"
#include "ntp.h"
#include "status_light.h"
#include "update.h"

namespace web {

namespace {

constexpr char kTag[] = "web";

std::string ownName; // the host name in use, which changes at the next restart

constexpr char kPage[] = R"(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Ccircle cx='16' cy='16' r='15' fill='%23222'/%3E%3Ccircle cx='16' cy='16' r='10' fill='none' stroke='%23a050ff' stroke-width='4'/%3E%3C/svg%3E">
<title>MuteMe box</title>
<style>
:root{color-scheme:light dark;--bg:#f3f4f6;--card:#fff;--text:#1f2328;--muted:#6b7280;--line:#d6d9de;--field:#fff;--accent:#2563eb;--accent-text:#fff}
@media (prefers-color-scheme:dark){:root{--bg:#16181c;--card:#1f2228;--text:#e6e8eb;--muted:#9aa1ab;--line:#353a42;--field:#16181c;--accent:#3b82f6}}
*{box-sizing:border-box}
body{font:15px/1.45 system-ui,sans-serif;margin:0;background:var(--bg);color:var(--text)}
main{max-width:46rem;margin:0 auto;padding:1.5rem 1rem 3rem}
header{display:flex;align-items:center;gap:1rem;flex-wrap:wrap;margin-bottom:1rem}
h1{font-size:1.6rem;margin:0;flex:1}
h2{font-size:1rem;margin:0 0 .9rem}
section{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:1.1rem 1.2rem;margin-bottom:1rem}
.pill{display:inline-flex;align-items:center;gap:.45rem;font-weight:600}
.dot{width:.7rem;height:.7rem;border-radius:50%;background:var(--muted)}
.ok .dot{background:#16a34a}.online .dot{background:#2563eb}.waiting .dot{background:#d97706}.bad .dot{background:#dc2626}
.missing .dot{animation:blink 2s steps(1) infinite}@keyframes blink{50%{opacity:0}}
#key summary{cursor:pointer;width:max-content}#key .cols2{display:grid;grid-template-columns:1fr 1fr;gap:.3rem 1rem;margin-top:.6rem}#key dl{grid-template-columns:8.5rem 1fr;align-content:start}
h3{font-size:.75rem;text-transform:uppercase;letter-spacing:.06em;color:var(--muted);margin:0 0 .6rem;font-weight:600}
.facts{display:grid;grid-template-columns:1fr 1fr;gap:1rem 2rem}
dl{display:grid;grid-template-columns:7.5rem 1fr;gap:.3rem .8rem;margin:0}
dt{color:var(--muted)}dd{margin:0;overflow-wrap:anywhere}
.swatch{display:inline-block;width:.75rem;height:.75rem;border-radius:50%;margin-right:.4rem;vertical-align:-.05rem;border:1px solid var(--line)}
.pressed{font-weight:600;color:#16a34a}
#footer{margin:1rem 0 0;padding-top:.8rem;border-top:1px solid var(--line)}
.grid{display:grid;grid-template-columns:9.5rem 1fr;gap:.6rem 1rem;align-items:center}
.grid label{color:var(--muted);align-self:start;line-height:2.2rem}
.reply:empty{display:none}
.found{display:flex;flex-direction:column;gap:.3rem}
.found button{height:auto;min-height:2.2rem;text-align:left;display:flex;justify-content:space-between;gap:1rem}
.found .ip{color:var(--muted);font-variant-numeric:tabular-nums}
.row{display:flex;gap:.5rem;flex-wrap:wrap;align-items:center}
.end{display:flex;gap:.75rem;align-items:center;margin-left:auto}
.row input:not([type=file]){flex:1 1 10rem}
#look,#colour,#statuslight,#mutemelight,#mode{flex:1 1 0;min-width:0}
input,select,button{font:inherit;color:inherit;height:2.2rem;border-radius:6px;border:1px solid var(--line);background:var(--field);padding:0 .6rem}
input:not([type=file]){width:100%;min-width:0}
input[type=file]{border:0;padding:0;height:auto;background:none}
input[type=file]::file-selector-button{font:inherit;color:inherit;height:2.2rem;border-radius:6px;border:1px solid var(--line);background:var(--card);padding:0 1rem;margin-right:.75rem;cursor:pointer}
input[type=file]::file-selector-button:hover{border-color:var(--muted)}
button{background:var(--card);cursor:pointer;padding:0 1rem;white-space:nowrap;flex-shrink:0}
button:hover{border-color:var(--muted)}
button.primary{background:var(--accent);color:var(--accent-text);border-color:rgba(0,0,0,.25)}
button:disabled{opacity:.5;cursor:default}
[hidden]{display:none!important}
.note{color:var(--muted);font-size:.87rem;margin:.9rem 0 0}
.more{position:relative}
#more{padding:0 .75rem;font-weight:700;letter-spacing:.08em}
#menu{position:absolute;right:0;top:calc(100% + .35rem);z-index:1;display:flex;flex-direction:column;min-width:12rem;padding:.3rem;background:var(--card);border:1px solid var(--line);border-radius:8px;box-shadow:0 6px 20px rgba(0,0,0,.18)}
#menu button,#menu a{display:flex;align-items:center;height:2.2rem;padding:0 .7rem;border:0;border-radius:5px;background:none;color:inherit;text-decoration:none;white-space:nowrap}
#menu button:hover,#menu a:hover{background:var(--bg)}
#menu hr{width:100%;border:0;border-top:1px solid var(--line);margin:.3rem 0}
.reply{color:var(--muted);font-size:.9rem;margin:.8rem 0 0}
button.primary{min-width:6.5rem}
pre{background:#111418;color:#d6d9de;border-radius:6px;padding:.8rem;margin:0;overflow:auto;height:22rem;font-size:12.5px;line-height:1.4}
@media (min-width:62rem){main{max-width:68rem}.cols{display:grid;grid-template-columns:1fr 1fr;gap:0 1rem;grid-template-areas:'box net' 'comp fw'}.cols section{display:flex;flex-direction:column}#box{grid-area:box}#comp{grid-area:comp}#net{grid-area:net}#fw{grid-area:fw}}
@media (max-width:40rem){.facts{grid-template-columns:1fr}#key .cols2{grid-template-columns:1fr}}
@media (max-width:30rem){.grid{grid-template-columns:1fr;gap:.25rem}.grid label{margin-top:.4rem;line-height:1.45}}
</style>
<main>
<header><div style="flex:1"><h1 id="name">MuteMe box</h1>
<div id="pill" class="pill"><span class="dot"></span><span id="state">Loading</span></div></div>
<div class="row"><button id="identify" title="Flashes the MuteMe and the status light for 10 s">Identify</button>
<button id="restart" title="MuteMe drops out of Companion for a few seconds">Restart</button>
<div class="more"><button id="more" title="More" aria-label="More" aria-haspopup="menu">&middot;&middot;&middot;</button>
<div id="menu" role="menu" hidden><button id="savelog" role="menuitem">Save log</button>
<a role="menuitem" href="https://github.com/Event-Engineering/muteme-network-box/releases" target="_blank" rel="noopener">Firmware releases</a>
<hr><button id="reset" role="menuitem">Reset all settings</button></div></div></div></header>
<section><div class="facts">
<div><h3>Network</h3><dl id="network"></dl></div>
<div><h3>Status</h3><dl id="surface"></dl></div>
</div><p id="footer" class="note"></p>
<details id="key" class="note"><summary>Status light</summary><div class="cols2"><dl>
<dt><span class="swatch" style="background:#16a34a"></span>Green</dt><dd>Connected to Companion</dd>
<dt><span class="swatch" style="background:#2563eb"></span>Blue</dt><dd>On the network, no Companion</dd>
<dt><span class="swatch" style="background:#d97706"></span>Amber</dt><dd>Waiting for an address</dd>
<dt><span class="swatch" style="background:#dc2626"></span>Red</dt><dd>No Ethernet link</dd>
<dt><span class="swatch" style="background:#dc2626"></span>Red, flashing</dt><dd>Fault: see the log, then restart</dd>
</dl><dl>
<dt><span class="swatch" style="background:#fff"></span>White</dt><dd>Starting</dd>
<dt><span class="swatch" style="background:#fff"></span>White, flashing</dt><dd>Identify</dd>
<dt><span class="swatch" style="visibility:hidden"></span>Slow blink</dt><dd>No MuteMe</dd>
<dt><span class="swatch" style="visibility:hidden"></span>Off briefly</dt><dd>MuteMe touched</dd>
</dl></div></details></section>
<div class="cols">
<section id="box"><h2>This box</h2>
<div class="grid">
<label for="boxname">Name</label><input id="boxname" maxlength="32" placeholder="MuteMe box">
<label for="look">Without Companion</label><div class="row"><select id="look"><option value="off">Off</option>
<option value="steady">Steady</option><option value="flash">Flashing</option></select>
<select id="colour"><option>red</option><option>green</option><option>yellow</option><option>blue</option>
<option>purple</option><option>cyan</option><option>white</option></select></div>
<label for="statuslight">Status light</label><div class="row"><select id="statuslight"><option value="normal">Normal</option>
<option value="dim">Dim</option><option value="off">Off</option></select></div>
<label for="mutemelight">MuteMe ring</label><div class="row"><select id="mutemelight"><option value="normal">Normal</option>
<option value="dim">Dim</option></select>
<span class="end"><button id="savebox" class="primary">Save</button></span></div>
</div><p id="boxsaved" class="reply"></p></section>
<section id="comp"><h2>Companion</h2>
<div class="grid"><label for="companion">Address</label><div class="row"><input id="companion" placeholder="192.168.1.50">
<span class="end"><button id="find" title="Looks for Companions on this network">Find</button>
<button id="save" class="primary">Save</button></span></div>
<span></span><div id="found" class="found" hidden></div></div><p id="saved" class="reply"></p></section>
<section id="net"><h2>Box address</h2>
<div class="grid">
<label for="mode">Address from</label><div class="row" id="moderow"><select id="mode"><option value="dhcp">DHCP</option><option value="static">Static</option></select></div>
<label for="ip" class="fixed">Address</label><input id="ip" class="fixed" placeholder="192.168.0.100">
<label for="mask" class="fixed">Mask</label><input id="mask" class="fixed" placeholder="255.255.255.0">
<label for="gateway" class="fixed">Gateway</label><div class="row fixed" id="gatewayrow"><input id="gateway" placeholder="optional">
<span class="end" id="applyend"><button id="apply" class="primary">Save and restart</button></span></div>
</div><p id="applied" class="reply"></p>
<p class="note">Falls back to 169.254.x.x after 30 s without DHCP.
Reset to DHCP: hold the MuteMe 10 s after power-up, or BOOT 5 s.</p></section>
<section id="fw"><h2>Update firmware</h2>
<div class="row"><input type="file" id="file" accept=".bin"><span class="end"><button id="send">Update</button></span></div><p id="result" class="reply"></p></section></div>
<section><h2>Log</h2><pre id="log"></pre></section>

</main>
<script>
const log = document.getElementById('log'), pill = document.getElementById('pill'), state = document.getElementById('state')
const kinds = { 'Connected to Companion': 'ok', 'On the network': 'online', 'Waiting for an address': 'waiting', 'Starting': 'waiting' }
const swatches = { red: '#ef4444', green: '#22c55e', yellow: '#eab308', blue: '#3b82f6', purple: '#a855f7', cyan: '#06b6d4', white: '#fff' }
const columns = {
	network: [['address', 'Address'], ['mask', 'Mask'], ['gateway', 'Gateway'], ['host', 'Host name'], ['mac', 'MAC'], ['link', 'Link']],
	surface: [['companion', 'Companion'], ['surfaceId', 'Surface ID'], ['connectedFor', 'Connected for'], ['reconnects', 'Reconnects'], ['muteme', 'MuteMe'],
		['button', 'Button'], ['touches', 'Touches'], ['led', 'MuteMe ring']],
}
function fill(id, facts) {
	const list = document.getElementById(id)
	list.replaceChildren()
	for (const [key, label] of columns[id]) {
		if (!(key in facts)) continue
		const term = document.createElement('dt'), value = document.createElement('dd')
		term.textContent = label
		value.textContent = facts[key]
		if (key === 'led') {
			const colour = swatches[facts.led.split(/[ ,]/)[0]]
			if (colour) {
				const dot = document.createElement('span')
				dot.className = 'swatch'
				dot.style.background = colour
				value.prepend(dot)
			}
		}
		if (key === 'button' && facts.button === 'pressed') value.className = 'pressed'
		list.append(term, value)
	}
}
let updateRoom = 0 // bytes, from /status
let host = '' // the box's host name, from /status
let reopening = false
const byAddress = /^[\d.]+$/.test(location.hostname) // opened by IP address rather than by name
// After a restart: wait for the box to go, then for it to answer at url, and open the page there.
async function reopenAt(url) {
	reopening = true
	state.textContent = 'Restarting'
	pill.className = 'pill waiting'
	const answers = at => fetch(at, { mode: 'no-cors', cache: 'no-store', signal: AbortSignal.timeout(2000) }).then(() => true, () => false)
	const pause = ms => new Promise(r => setTimeout(r, ms))
	for (let i = 0; i < 20 && await answers('/status'); i++) await pause(500)
	for (const until = Date.now() + 90000; Date.now() < until; await pause(1000)) {
		if (await answers(url + 'status')) { location.href = url; return }
	}
	reopening = false
	state.textContent = `Not back at ${url} after 90 s`
	pill.className = 'pill bad'
}
function showStatus(text) {
	const facts = {}
	for (const line of text.split('\n')) {
		const tab = line.indexOf('\t')
		if (tab > 0) facts[line.slice(0, tab)] = line.slice(tab + 1)
	}
	updateRoom = Number(facts.updateRoom) || 0
	host = facts.host || host
	if (reopening) return
	state.textContent = facts.state || 'Unknown'
	pill.className = 'pill ' + (kinds[facts.state] || 'bad') + (facts.muteme === 'not found' ? ' missing' : '')
	fill('network', facts)
	fill('surface', facts)
	document.getElementById('footer').textContent =
		`Up ${facts.uptime}. Firmware ${facts.firmware}. Last started by: ${facts.started}.`
}
async function refreshStatus() {
	if (reopening) return setTimeout(refreshStatus, 1000) // the box is going, or back under another name
	try {
		showStatus(await (await fetch('/status', { signal: AbortSignal.timeout(3000) })).text())
	} catch {
		if (!reopening) {
			state.textContent = 'No reply from the box'
			pill.className = 'pill bad'
		}
	}
	setTimeout(refreshStatus, 1000) // often enough to watch the button
}
let logFrom = null // the box's position after what is shown; null fetches everything kept
let logBoot = null // which run of the box that position belongs to
let logLength = 0
// Puts the time of day on each line in place of the box's ms since start, from NTP if the box has it, else this
// computer's clock. The log clock wraps after 49 days, hence the unsigned difference.
function withTimes(text, boxMs, wallMs) {
	return text.replace(/^([EWIDV]) \((\d+)\) /gm, (_, level, ms) => {
		const at = new Date(wallMs - ((boxMs - Number(ms)) >>> 0))
		const pad = (n, w = 2) => String(n).padStart(w, '0')
		return `${level} ${pad(at.getHours())}:${pad(at.getMinutes())}:${pad(at.getSeconds())}.${pad(at.getMilliseconds(), 3)} `
	})
}
async function refreshLog() {
	if (reopening) return setTimeout(refreshLog, 2000)
	let wait = 2000
	try {
		const reply = await (await fetch(logFrom === null ? '/log' : `/log?from=${logFrom}`, { signal: AbortSignal.timeout(3000) })).text()
		const newline = reply.indexOf('\n'), [next, boot, boxMs, ntpMs] = reply.slice(0, newline).split(' ')
		const text = withTimes(reply.slice(newline + 1), Number(boxMs), Number(ntpMs) || Date.now())
		if (logBoot !== null && boot !== logBoot) {
			// The box restarted, so the position meant nothing to it: start again, with everything it has kept.
			log.textContent = ''
			logLength = 0
			logFrom = null
			wait = 0
		} else {
			if (text) {
				const atEnd = log.scrollTop + log.clientHeight >= log.scrollHeight - 5
				log.append(text)
				logLength += text.length
				if (logLength > 65536) { log.textContent = log.textContent.slice(-32768); logLength = 32768 }
				if (atEnd) log.scrollTop = log.scrollHeight
			}
			logFrom = Number(next)
		}
		logBoot = boot
	} catch {}
	setTimeout(refreshLog, wait)
}
refreshStatus()
refreshLog()
const file = document.getElementById('file'), send = document.getElementById('send'), result = document.getElementById('result')
const post = (path, body) => fetch(path, { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body })
const boxname = document.getElementById('boxname'), look = document.getElementById('look'), colour = document.getElementById('colour')
const statuslight = document.getElementById('statuslight'), mutemelight = document.getElementById('mutemelight')
// A save shows on its button for 2 s, so nothing moves; anything more, or an error, goes under the card.
function answer(button, note, text, ok) {
	const rest = ok && text.startsWith('Saved') ? text.slice(5).replace(/^[.,]\s*/, '') : null
	note.textContent = rest === null ? text : rest.charAt(0).toUpperCase() + rest.slice(1)
	if (rest === null) return
	button.dataset.label ??= button.textContent
	button.style.minWidth = button.offsetWidth + 'px' // a shorter label mustn't shrink it
	button.textContent = 'Saved \u2713'
	clearTimeout(button.timer)
	button.timer = setTimeout(() => { button.textContent = button.dataset.label }, 2000)
}
const boxsaved = document.getElementById('boxsaved'), heading = document.getElementById('name')
const showName = () => { heading.textContent = document.title = boxname.value || 'MuteMe box'; colour.hidden = look.value === 'off' }
look.onchange = showName
fetch('/box').then(r => r.text()).then(t => {
	const lines = t.split('\n')
	boxname.value = lines[0]
	look.value = lines[1]
	colour.value = lines[2]
	statuslight.value = lines[3] || 'normal'
	mutemelight.value = lines[4] || 'normal'
	showName()
})
const savebox = document.getElementById('savebox')
savebox.onclick = async () => {
	try {
		const reply = await post('/box', [boxname.value, look.value, colour.value, statuslight.value, mutemelight.value].join('\n'))
		answer(savebox, boxsaved, await reply.text(), reply.ok)
		if (reply.ok) showName()
		const newHost = reply.headers.get('X-New-Host')
		if (newHost) {
			const url = byAddress ? location.origin + '/' : `http://${newHost}.local/`
			if (confirm(`Restart now to use the new host name? The page reopens at ${url}`)) {
				boxsaved.textContent = ''
				await post('/restart', '')
				reopenAt(url)
			}
		}
	} catch { boxsaved.textContent = 'Failed: no reply from the box' }
}
document.getElementById('identify').onclick = () => post('/identify', '').catch(() => {})
document.getElementById('restart').onclick = () => {
	if (confirm('Restart? MuteMe drops out of Companion for a few seconds.')) post('/restart', '').then(() => reopenAt(location.origin + '/'), () => {})
}
const menu = document.getElementById('menu')
document.getElementById('more').onclick = event => { menu.hidden = !menu.hidden; event.stopPropagation() }
document.addEventListener('click', () => { menu.hidden = true })
document.addEventListener('keydown', event => { if (event.key === 'Escape') menu.hidden = true })
document.getElementById('savelog').onclick = () => {
	const link = document.createElement('a')
	link.href = URL.createObjectURL(new Blob([log.textContent], { type: 'text/plain' }))
	link.download = document.title.toLowerCase().replace(/[^a-z0-9]+/g, '-') + '-log.txt'
	link.click()
	URL.revokeObjectURL(link.href)
}
document.getElementById('reset').onclick = async () => {
	if (!confirm('Reset all settings and restart on DHCP?')) return
	try {
		const reply = await post('/reset', '')
		if (reply.ok) reopenAt('http://muteme-box.local/')
		else alert(await reply.text())
	} catch { alert('Failed: no reply from the box') }
}
const companion = document.getElementById('companion'), saved = document.getElementById('saved')
fetch('/companion').then(r => r.text()).then(t => { companion.value = t })
const find = document.getElementById('find'), found = document.getElementById('found')
find.onclick = async () => {
	find.disabled = true
	saved.textContent = 'Looking'
	found.hidden = true
	let lines = []
	try {
		for (let tries = 0; tries < 20; tries++) {
			lines = (await (await fetch('/companions')).text()).split('\n').filter(Boolean)
			if (lines[0] === 'done' && tries > 0) break
			await new Promise(r => setTimeout(r, 500))
		}
	} catch {}
	const results = lines.slice(1).map(l => l.split('\t'))
	found.replaceChildren(...results.map(([name, ip]) => {
		const pick = document.createElement('button')
		pick.innerHTML = '<span></span><span class="ip"></span>'
		pick.firstChild.textContent = name
		pick.lastChild.textContent = ip
		pick.onclick = () => { companion.value = ip; found.hidden = true; saved.textContent = 'Press Save to use it' }
		return pick
	}))
	found.hidden = results.length === 0
	saved.textContent = results.length ? '' : 'None found'
	find.disabled = false
}
const save = document.getElementById('save')
save.onclick = async () => {
	try {
		const reply = await fetch('/companion', { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body: companion.value })
		answer(save, saved, await reply.text(), reply.ok)
	} catch { saved.textContent = 'Failed: no reply from the box' }
}
const mode = document.getElementById('mode'), fixed = document.querySelectorAll('.fixed'), applied = document.getElementById('applied')
const fields = ['ip', 'mask', 'gateway'].map(id => document.getElementById(id))
const applyEnd = document.getElementById('applyend')
const showFixed = () => {
	const isStatic = mode.value === 'static'
	fixed.forEach(e => { e.hidden = !isStatic })
	document.getElementById(isStatic ? 'gatewayrow' : 'moderow').append(applyEnd) // Save sits on the last row shown
}
mode.onchange = showFixed
fetch('/network').then(r => r.text()).then(t => {
	const lines = t.split('\n')
	mode.value = lines[0]
	fields.forEach((f, i) => { f.value = lines[i + 1] || '' })
	showFixed()
})
const apply = document.getElementById('apply')
apply.onclick = async () => {
	const body = [mode.value, ...fields.map(f => f.value)].join('\n')
	try {
		const reply = await fetch('/network', { method: 'POST', headers: { 'X-MuteMe-Box': '1' }, body })
		answer(apply, applied, await reply.text(), reply.ok)
		if (reply.ok) reopenAt(mode.value === 'static' ? `http://${fields[0].value.trim()}/` : byAddress ? `http://${host}.local/` : location.origin + '/')
	} catch { applied.textContent = 'Failed: no reply from the box' }
}
send.onclick = async () => {
	const chosen = file.files[0]
	if (!chosen) return
	// The box refuses these too, but only after the browser has started sending, which can look like a lost connection.
	const kb = bytes => `${Math.round(bytes / 1024)} KB`
	if (updateRoom && chosen.size > updateRoom) {
		result.textContent = `Too big to be this box's firmware (${kb(chosen.size)}; it takes up to ${kb(updateRoom)})`
		file.value = ''
		return
	}
	send.disabled = true
	result.textContent = 'Sending, do not unplug'
	try {
		const reply = await post('/update', chosen)
		result.textContent = await reply.text()
		if (!reply.ok) file.value = '' // refused by the box
		else reopenAt(location.origin + '/')
	} catch { result.textContent = 'Failed: the connection was lost' }
	send.disabled = false
}
</script></html>)";

esp_err_t sendPage(httpd_req_t *request) {
	httpd_resp_set_type(request, "text/html");
	return httpd_resp_send(request, kPage, sizeof kPage - 1);
}

// Lines of "key<tab>value"; the page lays them out.
esp_err_t sendStatus(httpd_req_t *request) {
	const ethernet::Details net = ethernet::details();
	std::string text;
	const auto add = [&](const char *key, const std::string &value) {
		if (!value.empty()) text += std::string(key) + "\t" + value + "\n";
	};
	add("state", status_light::name(status_light::current()));
	add("address", net.address.empty() ? "none yet" : net.address + " (" + net.how + ")");
	add("mask", net.mask);
	add("gateway", net.gateway);
	add("host", net.hostName);
	add("mac", net.mac);
	add("link", net.link);
	text += app::status();
	add("uptime", formatDuration(static_cast<uint32_t>(esp_timer_get_time() / 1000000)));
	add("firmware", std::string(esp_app_get_description()->version) + " (" +
						std::string(esp_app_get_elf_sha256_str()).substr(0, 8) + ")");
	add("started", restart::lastReason());
	add("updateRoom", std::to_string(update::room()));
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_send(request, text.data(), text.size());
}

// Only what is new since ?from=, so the open page sends a few hundred bytes every 2 s rather than 16 KB. Network
// traffic seems to upset the MuteMe's touch sensing (see docs/scope.md). The first line is the next ?from=, then
// a number that is different after every restart, as positions start again from 0, then the box's log clock (ms
// since start) and the time of day in ms since 1970, or 0 without NTP.
esp_err_t sendLog(httpd_req_t *request) {
	size_t from = SIZE_MAX;
	char query[32] = {}, value[16] = {};
	if (httpd_req_get_url_query_str(request, query, sizeof query) == ESP_OK &&
		httpd_query_key_value(query, "from", value, sizeof value) == ESP_OK) {
		from = strtoul(value, nullptr, 10);
	}
	size_t next = 0;
	const std::string text = log_buffer::read(from, next);
	static const uint32_t boot = esp_random();
	const std::string head = std::to_string(next) + " " + std::to_string(boot) + " " + std::to_string(esp_log_timestamp()) +
							 " " + std::to_string(ntp::nowMs()) + "\n";
	httpd_resp_set_type(request, "text/plain");
	httpd_resp_send_chunk(request, head.data(), head.size());
	if (!text.empty()) httpd_resp_send_chunk(request, text.data(), text.size());
	return httpd_resp_send_chunk(request, nullptr, 0);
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
	const std::string host = hostName(*parsed.config);
	if (host == ownName) return httpd_resp_sendstr(request, "Saved");
	httpd_resp_set_hdr(request, "X-New-Host", host.c_str()); // the page offers to restart and reopen there
	return httpd_resp_sendstr(request, "Saved. Restart to use the new host name");
}

esp_err_t startIdentify(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	app::identify();
	return httpd_resp_sendstr(request, "Identifying");
}

esp_err_t startRestart(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	ESP_LOGI(kTag, "Restart asked for on the page");
	httpd_resp_sendstr(request, "Restarting");
	restart::soon(restart::Why::Page);
	return ESP_OK;
}

esp_err_t startReset(httpd_req_t *request) {
	if (!isFromOurPage(request)) return ESP_OK;
	ESP_LOGW(kTag, "Reset of all settings asked for on the page");
	if (settings::resetAll() != ESP_OK) {
		return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not clear the settings");
	}
	httpd_resp_sendstr(request, "Cleared, restarting at http://muteme-box.local/");
	restart::soon(restart::Why::AllReset);
	return ESP_OK;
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
								  ? "Saved, restarting at http://" + hostName(settings::box()) + ".local/"
								  : "Saved, restarting at http://" + formatIpv4(parsed.config->ip) + "/";
	httpd_resp_sendstr(request, reply.c_str());
	restart::soon(restart::Why::Settings);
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

esp_err_t sendCompanions(httpd_req_t *request) {
	httpd_resp_set_type(request, "text/plain");
	return httpd_resp_sendstr(request, bonjour::companions().c_str());
}

// For Companion's Discover list, which sets up satellites the way the Companion Satellite app takes it.
esp_err_t sendSetup(httpd_req_t *request) {
	httpd_resp_set_type(request, "application/json");
	return httpd_resp_sendstr(request, formatSetupConfig(settings::companionHost()).c_str());
}

esp_err_t saveSetup(httpd_req_t *request) {
	// Companion can't send our page's header, but sends JSON. A web page on another site can't send JSON here
	// without the browser asking first, which this server never allows, so this guards it the same way.
	char type[32] = {};
	if (httpd_req_get_hdr_value_str(request, "Content-Type", type, sizeof type) != ESP_OK ||
		std::string(type).rfind("application/json", 0) != 0) {
		return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Send JSON");
	}
	std::string body;
	if (!readBody(request, body)) return ESP_FAIL;
	const SetupParse parsed = parseSetupRequest(body);
	if (!parsed.error.empty()) return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, parsed.error.c_str());
	if (settings::setCompanionHost(parsed.host) != ESP_OK) {
		return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not save");
	}
	ESP_LOGI(kTag, "Companion address set by Companion's Discover list");
	return httpd_resp_sendstr(request, "OK");
}

using Handler = esp_err_t (*)(httpd_req_t *);

// The network host name as it was at start-up, which is when it is set.

// Every request comes through here, and is only answered if it was addressed to this box (see isOwnHost).
esp_err_t guarded(httpd_req_t *request) {
	char host[80] = {};
	const esp_err_t err = httpd_req_get_hdr_value_str(request, "Host", host, sizeof host);
	// With no Host header it isn't from a browser, which is where the danger is.
	if (err != ESP_ERR_NOT_FOUND && (err != ESP_OK || !isOwnHost(host, ownName))) {
		ESP_LOGW(kTag, "Refused a request addressed to another name");
		const std::string message = "Open this box by its IP address or at http://" + ownName + ".local/";
		httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, message.c_str());
		return ESP_FAIL; // close the connection, as a body may be unread
	}
	return reinterpret_cast<Handler>(request->user_ctx)(request);
}

esp_err_t add(httpd_handle_t server, const char *path, Handler handler, httpd_method_t method = HTTP_GET) {
	httpd_uri_t uri = {};
	uri.uri = path;
	uri.method = method;
	uri.handler = guarded;
	uri.user_ctx = reinterpret_cast<void *>(handler);
	return httpd_register_uri_handler(server, &uri);
}

} // namespace

bool isFromOurPage(httpd_req_t *request) {
	if (httpd_req_get_hdr_value_len(request, "X-MuteMe-Box") > 0) return true;
	httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Missing X-MuteMe-Box header");
	return false;
}

esp_err_t start() {
	ownName = hostName(settings::box());
	// Each refusal is logged here already; the server's own two lines per refusal only repeat it.
	esp_log_level_set("httpd_txrx", ESP_LOG_ERROR);
	esp_log_level_set("httpd_uri", ESP_LOG_ERROR);
	httpd_handle_t server = nullptr;
	httpd_config_t config = HTTPD_DEFAULT_CONFIG();
	config.stack_size = 8192;
	config.max_uri_handlers = 24;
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
	if (err == ESP_OK) err = add(server, "/restart", startRestart, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/reset", startReset, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/network", sendNetwork);
	if (err == ESP_OK) err = add(server, "/network", saveNetwork, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/update", update::handlePost, HTTP_POST);
	if (err == ESP_OK) err = add(server, "/companions", sendCompanions);
	if (err == ESP_OK) err = add(server, "/api/config", sendSetup);
	if (err == ESP_OK) err = add(server, "/api/config", saveSetup, HTTP_POST);
	return err;
}

} // namespace web
