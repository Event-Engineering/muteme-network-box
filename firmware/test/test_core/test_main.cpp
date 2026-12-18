// Runs on the PC: pio test -e native
#include <string>
#include <vector>

#include <unity.h>

#include "duration.h"
#include "firmware_image.h"
#include "satellite_setup.h"
#include "address_fallback.h"
#include "box_config.h"
#include "hold_to_reset.h"
#include "host_name.h"
#include "network_config.h"
#include "led_chooser.h"
#include "muteme.h"
#include "satellite_codec.h"
#include "satellite_session.h"

using namespace muteme;
using namespace satellite;

void setUp() {}
void tearDown() {}

// ---- MuteMe -------------------------------------------------------------------------------------

static void test_colour_rounding() {
	// The same cases as the Companion plugin, so both show the same colour.
	const struct {
		const char *name;
		Rgb colour;
		uint8_t led;
	} cases[] = {
		{"black", {0, 0, 0}, kLedOff},
		{"near black", {20, 10, 25}, kLedOff},
		{"red", {255, 0, 0}, kLedRed},
		{"dark red", {120, 0, 0}, kLedRed},
		{"green", {0, 204, 0}, kLedGreen},
		{"blue", {0, 0, 255}, kLedBlue},
		{"yellow", {255, 255, 0}, kLedRed | kLedGreen},
		{"orange", {255, 140, 0}, kLedRed | kLedGreen},
		{"cyan", {0, 255, 255}, kLedGreen | kLedBlue},
		{"magenta", {255, 0, 255}, kLedRed | kLedBlue},
		{"pink", {255, 60, 200}, kLedRed | kLedBlue},
		{"white", {255, 255, 255}, kLedWhite},
		{"grey", {128, 128, 128}, kLedWhite},
		{"red with a little green", {255, 100, 0}, kLedRed},
		{"just below the threshold", {31, 0, 0}, kLedOff},
		{"at the threshold", {32, 0, 0}, kLedRed},
		{"just under half", {255, 127, 0}, kLedRed},
		{"just over half", {255, 128, 0}, kLedRed | kLedGreen},
	};
	for (const auto &c : cases) TEST_ASSERT_EQUAL_HEX8_MESSAGE(c.led, colourToLed(c.colour), c.name);
}

static void test_recognises_mutemes() {
	TEST_ASSERT_TRUE(isMuteMe(0x20a0, 0x42da));
	TEST_ASSERT_TRUE(isMuteMe(0x20a0, 0x42db));
	TEST_ASSERT_FALSE(isMuteMe(0x20a0, 0x1234));
	TEST_ASSERT_FALSE(isMuteMe(0x16c0, 0x42da));
}

struct Touch {
	TouchTracker tracker;
	uint32_t now;
	int presses = 0;
	int releases = 0;

	explicit Touch(uint32_t start = 1000) : now(start) {}
	void count(TouchChange change) {
		if (change == TouchChange::Pressed) presses++;
		if (change == TouchChange::Released) releases++;
	}
	void report(uint8_t state) {
		const uint8_t data[8] = {0, 0, 0, state, 0, 0, 0, 0};
		count(tracker.onReport(data, sizeof data, now));
	}
	void wait(uint32_t ms) {
		while (ms--) {
			now++;
			count(tracker.tick(now));
		}
	}
	// As recorded from a real MuteMe: held, idle 8 ms later, repeating every 48 ms.
	void hold(uint32_t ms) {
		for (uint32_t t = 0; t < ms; t += 48) {
			report(0x01);
			wait(8);
			report(0x00);
			wait(40);
		}
	}
	void expect(int wantPresses, int wantReleases) {
		TEST_ASSERT_EQUAL_INT(wantPresses, presses);
		TEST_ASSERT_EQUAL_INT(wantReleases, releases);
	}
};

static void test_holding_is_one_press() {
	Touch t;
	t.hold(3000);
	t.expect(1, 0);
	t.report(0x02);
	t.expect(1, 1);
	t.wait(1000);
	t.expect(1, 1);
}

static void test_release_report_lost() {
	Touch t;
	t.report(0x01);
	t.wait(TouchTracker::kReleaseTimeoutMs - 1);
	t.expect(1, 0);
	t.wait(1);
	t.expect(1, 1);
}

static void test_touch_edge_cases() {
	Touch t;
	t.report(0x00);
	t.report(0x02);
	t.report(0x09);
	const uint8_t tooShort[3] = {0, 0, 0};
	t.count(t.tracker.onReport(tooShort, sizeof tooShort, t.now));
	t.expect(0, 0);
	t.report(0x04);
	t.expect(1, 0);
	t.count(t.tracker.reset()); // unplugged while held
	t.expect(1, 1);
}

static void test_touch_survives_clock_wrap() {
	Touch t(0xffffffffu - 100);
	t.hold(500);
	t.expect(1, 0);
	t.wait(300);
	t.expect(1, 1);
}

// ---- Satellite line format ----------------------------------------------------------------------

static void test_parses_companions_conformance_cases() {
	// From satellite-protocol/assets/satellite-protocol-corpus.json in bitfocus/companion. Its case about
	// JavaScript prototype keys is left out.
	const struct {
		const char *name;
		const char *body;
		Params expected;
	} cases[] = {
		{"single", "KEY=value", {{"KEY", "value"}}},
		{"multiple", "A=1 B=2 C=3", {{"A", "1"}, {"B", "2"}, {"C", "3"}}},
		{"empty value", "KEY=", {{"KEY", ""}}},
		{"valueless flag", "FLAG", {{"FLAG", std::nullopt}}},
		{"flags mixed with pairs", "A=1 FLAG B=2", {{"A", "1"}, {"FLAG", std::nullopt}, {"B", "2"}}},
		{"first = only", "X=a=b=c", {{"X", "a=b=c"}}},
		{"base64 padding", "BITMAP=aGVsbG8=", {{"BITMAP", "aGVsbG8="}}},
		{"quoted spaces", "TEXT=\"hello world\"", {{"TEXT", "hello world"}}},
		{"quotes mid-token", "KEY=va\"lue\"", {{"KEY", "value"}}},
		{"quoted key", "\"quoted key\"=v", {{"quoted key", "v"}}},
		{"escaped quote", "KEY=\"a\\\"b\"", {{"KEY", "a\"b"}}},
		{"escaped backslash", "KEY=\"a\\\\b\"", {{"KEY", "a\\b"}}},
		{"escaped space", "KEY=a\\ b", {{"KEY", "a b"}}},
		{"dangling backslash", "KEY=a\\", {{"KEY", "a"}}},
		{"tabs are not separators", "A=1\tB=2", {{"A", "1\tB=2"}}},
		{"consecutive spaces", "A=1  B=2", {{"A", "1"}, {"B", "2"}}},
		{"outer spaces", "  A=1 B=2  ", {{"A", "1"}, {"B", "2"}}},
		{"empty line", "", {}},
		{"empty key", "=x A=1", {{"A", "1"}}},
	};
	for (const auto &c : cases) TEST_ASSERT_TRUE_MESSAGE(parseParams(c.body) == c.expected, c.name);
}

static void test_quoted_values_round_trip() {
	for (const std::string value : {"", "plain", "with spaces", "a=b=c", "\"", "\\", "\\\"", "ends with \\"}) {
		TEST_ASSERT_EQUAL_STRING(value.c_str(), parseLine("X V=" + quote(value)).value("V").c_str());
	}
	TEST_ASSERT_EQUAL_STRING("\"a b\"", quote("a\nb").c_str());
}

static void test_parses_colours() {
	const auto colour = parseColour("#ff8001");
	TEST_ASSERT_TRUE(colour.has_value());
	TEST_ASSERT_EQUAL_UINT8(0xff, colour->r);
	TEST_ASSERT_EQUAL_UINT8(0x80, colour->g);
	TEST_ASSERT_EQUAL_UINT8(0x01, colour->b);
	for (const char *bad : {"", "#fff", "ff8001", "#ff80zz", "#ff80011"}) TEST_ASSERT_FALSE(parseColour(bad).has_value());
}

static void test_base64() {
	for (const std::string text : {"", "a", "ab", "abc", "abcd", "{\"identify\":true}"}) {
		TEST_ASSERT_EQUAL_STRING(text.c_str(), base64Decode(base64Encode(text))->c_str());
	}
	TEST_ASSERT_EQUAL_STRING("aGVsbG8=", base64Encode("hello").c_str());
	TEST_ASSERT_FALSE(base64Decode("not base64!").has_value());
}

static void test_line_buffer() {
	LineBuffer buffer(10);
	std::vector<std::string> lines;
	const auto push = [&](const std::string &data) {
		buffer.push(data.data(), data.size(), [&](const std::string &line) { lines.push_back(line); });
	};
	push("on");
	push("e\r\ntwo\nthr");
	TEST_ASSERT_TRUE((lines == std::vector<std::string>{"one", "two"}));
	push("ee\n0123456789\n0123456789X and more");
	push(" still the long line\nafter\n");
	TEST_ASSERT_TRUE((lines == std::vector<std::string>{"one", "two", "three", "0123456789", "after"}));
}

// ---- Satellite session --------------------------------------------------------------------------

struct Link {
	std::vector<std::string> sent;
	std::vector<uint8_t> leds;
	std::vector<bool> identify;
	std::vector<bool> registered;
	uint32_t now = 5000;
	Session session{"muteme-box:aabbcc", "MuteMe box",
					{[this](const std::string &line) { sent.push_back(line); },
					 [this](Rgb colour) { leds.push_back(colourToLed(colour)); },
					 [this](bool on) { identify.push_back(on); }, [this](bool on) { registered.push_back(on); }}};

	void receive(const std::string &line) {
		const std::string data = line + " \n"; // Companion puts a space before the newline
		session.onData(data.data(), data.size(), now);
	}
	bool wait(uint32_t ms) {
		while (ms--) {
			now++;
			if (!session.tick(now)) return false;
		}
		return true;
	}
	int count(const std::string &command) const {
		int n = 0;
		for (const auto &line : sent) n += line.rfind(command, 0) == 0;
		return n;
	}
	void begin() {
		session.onConnected(now);
		receive("BEGIN CompanionVersion=\"5.1.4\" ApiVersion=\"1.17.0\"");
		receive("CAPS SUBSCRIPTIONS=0 NONSQUARE=1");
	}
	void register_() {
		session.setPresent(true, now);
		begin();
		receive("ADD-DEVICE OK DEVICEID=\"muteme-box:aabbcc\"");
	}
};

static void test_registers_one_key_with_a_colour() {
	Link link;
	link.session.setPresent(true, link.now);
	link.session.onConnected(link.now);
	TEST_ASSERT_EQUAL_INT(0, link.count("ADD-DEVICE")); // not before BEGIN
	link.begin();
	TEST_ASSERT_EQUAL_INT(1, link.count("ADD-DEVICE"));
	TEST_ASSERT_EQUAL_CHAR('\n', link.sent.back().back());

	const Message add = parseLine(link.sent.back().substr(0, link.sent.back().size() - 1));
	TEST_ASSERT_EQUAL_STRING("muteme-box:aabbcc", add.value("DEVICEID").c_str());
	TEST_ASSERT_EQUAL_STRING("MuteMe box", add.value("PRODUCT_NAME").c_str());
	TEST_ASSERT_EQUAL_STRING("1", add.value("KEYS_TOTAL").c_str());
	TEST_ASSERT_EQUAL_STRING("1", add.value("KEYS_PER_ROW").c_str());
	TEST_ASSERT_EQUAL_STRING("hex", add.value("COLORS").c_str());
	TEST_ASSERT_EQUAL_STRING("0", add.value("BRIGHTNESS").c_str());
	TEST_ASSERT_TRUE(base64Decode(add.value("CONFIG_FIELDS"))->find("\"id\":\"identify\"") != std::string::npos);

	TEST_ASSERT_FALSE(link.session.registered());
	link.receive("ADD-DEVICE OK DEVICEID=\"muteme-box:aabbcc\"");
	TEST_ASSERT_TRUE(link.session.registered());
}

static void test_sends_press_and_release_once() {
	Link link;
	link.session.setPressed(true); // nothing to send to yet
	link.register_();
	link.session.setPressed(true);
	link.session.setPressed(true);
	link.session.setPressed(false);
	link.session.setPressed(false);
	TEST_ASSERT_EQUAL_INT(2, link.count("KEY-PRESS"));
	TEST_ASSERT_EQUAL_STRING("KEY-PRESS DEVICEID=\"muteme-box:aabbcc\" KEY=0 PRESSED=1\n",
							 link.sent[link.sent.size() - 2].c_str());
	TEST_ASSERT_EQUAL_STRING("KEY-PRESS DEVICEID=\"muteme-box:aabbcc\" KEY=0 PRESSED=0\n", link.sent.back().c_str());
}

static void test_follows_the_button_colour() {
	Link link;
	link.register_();
	const std::string state = "KEY-STATE DEVICEID=\"muteme-box:aabbcc\" KEY=0 PRESSED=0 TYPE=\"BUTTON\"";
	link.receive(state + " COLOR=\"#ff0000\" TEXTCOLOR=\"#ffffff\"");
	link.receive(state + " COLOR=\"#00ff00\"");
	link.receive(state); // no colour: off, not stale
	link.receive(state + " COLOR=\"#0000ff\"");
	link.receive("KEYS-CLEAR DEVICEID=\"muteme-box:aabbcc\"");
	link.receive("KEY-STATE DEVICEID=\"someone-else\" KEY=0 COLOR=\"#ffffff\"");
	link.receive("SOMETHING-NEW DEVICEID=\"muteme-box:aabbcc\" COLOR=\"#ffffff\"");
	TEST_ASSERT_TRUE((link.leds == std::vector<uint8_t>{kLedRed, kLedGreen, kLedOff, kLedBlue, kLedOff}));
}

static void test_identify_from_companion() {
	Link link;
	link.register_();
	link.receive("DEVICE-CONFIG DEVICEID=\"muteme-box:aabbcc\" CONFIG=" + quote(base64Encode("{\"identify\":true}")));
	link.receive("DEVICE-CONFIG DEVICEID=\"muteme-box:aabbcc\" CONFIG=" + quote(base64Encode("{\"identify\":false}")));
	TEST_ASSERT_TRUE((link.identify == std::vector<bool>{true, false}));
}

static void test_keeps_the_connection_alive() {
	Link link;
	link.register_();
	for (int i = 0; i < 10; i++) {
		TEST_ASSERT_TRUE(link.wait(Session::kPingIntervalMs));
		TEST_ASSERT_EQUAL_INT(i + 1, link.count("PING"));
		link.receive("PONG");
	}
	link.receive("PING");
	TEST_ASSERT_EQUAL_STRING("PONG\n", link.sent.back().c_str());
}

static void test_gives_up_on_a_silent_connection() {
	Link link;
	link.register_();
	TEST_ASSERT_TRUE(link.wait(Session::kSilenceTimeoutMs - 1));
	TEST_ASSERT_FALSE(link.wait(1));
	link.session.onDisconnected();
	TEST_ASSERT_FALSE(link.session.registered());
	TEST_ASSERT_TRUE(link.wait(60000)); // nothing more to give up on
}

static void test_retries_registration_until_accepted() {
	Link link;
	link.session.setPresent(true, link.now);
	link.begin();
	// Companion still holds our old connection: no reply comes here.
	link.wait(Session::kRegisterRetryMs);
	TEST_ASSERT_EQUAL_INT(2, link.count("ADD-DEVICE"));
	link.receive("ADD-DEVICE ERROR DEVICEID=\"muteme-box:aabbcc\" MESSAGE=\"Invalid something\"");
	TEST_ASSERT_FALSE(link.session.registered());
	TEST_ASSERT_EQUAL_STRING("Invalid something", link.session.addError().c_str()); // for the page
	link.wait(Session::kRegisterRetryMs);
	TEST_ASSERT_EQUAL_INT(3, link.count("ADD-DEVICE"));
	link.receive("ADD-DEVICE ERROR DEVICEID=\"muteme-box:aabbcc\" MESSAGE=\"Device already added\"");
	TEST_ASSERT_TRUE(link.session.registered());
	TEST_ASSERT_EQUAL_STRING("", link.session.addError().c_str());
	link.receive("PONG");
	link.wait(Session::kRegisterRetryMs * 2);
	TEST_ASSERT_EQUAL_INT(3, link.count("ADD-DEVICE"));
}

static void test_unplugging_the_muteme_removes_the_surface() {
	Link link;
	link.register_();
	link.session.setPressed(true);
	link.session.setPresent(false, link.now);
	TEST_ASSERT_EQUAL_INT(2, link.count("KEY-PRESS")); // released first
	TEST_ASSERT_EQUAL_STRING("REMOVE-DEVICE DEVICEID=\"muteme-box:aabbcc\"\n", link.sent.back().c_str());
	link.receive("ADD-DEVICE OK DEVICEID=\"muteme-box:aabbcc\""); // late reply
	TEST_ASSERT_FALSE(link.session.registered());

	link.session.setPresent(true, link.now);
	link.receive("ADD-DEVICE OK DEVICEID=\"muteme-box:aabbcc\"");
	TEST_ASSERT_TRUE(link.session.registered());
}

static void test_reconnects_cleanly_while_held() {
	Link link;
	link.register_();
	link.session.setPressed(true);
	link.session.onDisconnected();
	link.session.setPressed(false); // let go while disconnected
	link.begin();
	link.receive("ADD-DEVICE OK DEVICEID=\"muteme-box:aabbcc\"");
	TEST_ASSERT_TRUE(link.session.registered());
	TEST_ASSERT_EQUAL_INT(1, link.count("KEY-PRESS")); // no stray release or press
	TEST_ASSERT_TRUE((link.registered == std::vector<bool>{true, false, true}));
}

// ---- LED and settings ---------------------------------------------------------------------------

static void test_led_follows_companion_and_identify() {
	LedChooser led;
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(0));
	led.setConnected(true);
	led.setColour({255, 0, 0});
	TEST_ASSERT_EQUAL_HEX8(kLedRed, led.at(0));

	led.setIdentify(true);
	TEST_ASSERT_EQUAL_HEX8(kLedWhite, led.at(1000));
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(1250));
	led.setColour({0, 0, 255}); // kept for afterwards
	TEST_ASSERT_EQUAL_HEX8(kLedWhite, led.at(1500));
	led.setIdentify(false);
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, led.at(1600));

	// The page's button flashes for a while, then stops by itself.
	led.identifyUntil(12000);
	TEST_ASSERT_EQUAL_HEX8(kLedWhite, led.at(2000));
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(11750));
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, led.at(12000));
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, led.at(12000 + LedChooser::kFlashMs * 2));
}

static void test_led_when_companion_does_not_have_the_surface() {
	LedChooser led;
	led.setConnected(true);
	led.setColour({0, 255, 0});
	led.setIdentify(true);
	led.setConnected(false); // colour and identify are Companion's, so they go
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(1000));
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(1250));

	led.setOfflineLook(OfflineLook::Steady, kLedRed);
	TEST_ASSERT_EQUAL_HEX8(kLedRed, led.at(0));
	TEST_ASSERT_EQUAL_HEX8(kLedRed, led.at(1500));

	led.setOfflineLook(OfflineLook::Flash, kLedBlue);
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, led.at(0));
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(LedChooser::kOfflineFlashMs));
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, led.at(LedChooser::kOfflineFlashMs * 2));

	led.identifyUntil(20000); // still works, to find the box
	TEST_ASSERT_EQUAL_HEX8(kLedWhite, led.at(10000));

	led.setConnected(true); // back: Companion's colour, never the offline look
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(21000));
}

static void test_setup_from_companion() {
	// As Companion's Discover list sends it.
	SetupParse r = parseSetupRequest(R"({"host":"192.168.9.44","port":16622})");
	TEST_ASSERT_EQUAL_STRING("", r.error.c_str());
	TEST_ASSERT_EQUAL_STRING("192.168.9.44", r.host.c_str());
	r = parseSetupRequest("{ \"port\" : 16622 ,\n \"host\" : \" show-pc.local \" }");
	TEST_ASSERT_EQUAL_STRING("show-pc.local", r.host.c_str());
	r = parseSetupRequest(R"({"host":"10.0.0.7"})"); // port is optional
	TEST_ASSERT_EQUAL_STRING("10.0.0.7", r.host.c_str());
	for (const char *bad : {"", "{}", R"({"host":7})", R"({"host":""})", R"({"host":"a b"})", R"({"host":"x)",
							R"({"host":"http://x"})", R"({"host":"x","port":16623})", "{\"host\":\"\\u0041\"}"}) {
		TEST_ASSERT_FALSE_MESSAGE(parseSetupRequest(bad).error.empty(), bad);
	}
	TEST_ASSERT_EQUAL_STRING(R"({"host":"10.0.0.7","port":16622,"protocol":"tcp"})", formatSetupConfig("10.0.0.7").c_str());
}

static void test_durations() {
	TEST_ASSERT_EQUAL_STRING("0 s", formatDuration(0).c_str());
	TEST_ASSERT_EQUAL_STRING("59 s", formatDuration(59).c_str());
	TEST_ASSERT_EQUAL_STRING("1 min 0 s", formatDuration(60).c_str());
	TEST_ASSERT_EQUAL_STRING("59 min 59 s", formatDuration(3599).c_str());
	TEST_ASSERT_EQUAL_STRING("1 h 0 min", formatDuration(3600).c_str());
	TEST_ASSERT_EQUAL_STRING("47 h 59 min", formatDuration(48 * 3600 - 1).c_str());
	TEST_ASSERT_EQUAL_STRING("2 days 0 h", formatDuration(48 * 3600).c_str());
}

static void test_led_described_for_the_page() {
	LedChooser led;
	TEST_ASSERT_EQUAL_STRING("off (no Companion)", led.describe(0).c_str());
	led.setOfflineLook(OfflineLook::Flash, 5); // purple
	TEST_ASSERT_EQUAL_STRING("purple, flashing (no Companion)", led.describe(0).c_str());
	led.setOfflineLook(OfflineLook::Steady, kLedRed);
	TEST_ASSERT_EQUAL_STRING("red (no Companion)", led.describe(0).c_str());
	led.setConnected(true);
	TEST_ASSERT_EQUAL_STRING("off", led.describe(0).c_str());
	led.setColour({0, 255, 255});
	TEST_ASSERT_EQUAL_STRING("cyan", led.describe(0).c_str());
	led.identifyUntil(5000);
	TEST_ASSERT_EQUAL_STRING("white, flashing (identify)", led.describe(4999).c_str());
	TEST_ASSERT_EQUAL_STRING("cyan", led.describe(5000).c_str()); // even before at() has noticed
	led.setDim(true);
	TEST_ASSERT_EQUAL_STRING("cyan, dimmed", led.describe(5000).c_str());
}

static void test_led_dims_all_but_identify() {
	LedChooser led;
	led.setDim(true);
	led.setOfflineLook(OfflineLook::Flash, kLedRed);
	TEST_ASSERT_EQUAL_HEX8(kLedRed | kLedDim, led.at(0));
	TEST_ASSERT_EQUAL_HEX8(kLedOff, led.at(LedChooser::kOfflineFlashMs)); // off stays plain off
	led.setConnected(true);
	led.setColour({0, 0, 255});
	TEST_ASSERT_EQUAL_HEX8(kLedBlue | kLedDim, led.at(0));
	led.setIdentify(true); // full brightness, to find the box
	TEST_ASSERT_EQUAL_HEX8(kLedWhite, led.at(0));
	led.setIdentify(false);
	led.setDim(false);
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, led.at(0));
}

static void test_reads_the_box_form() {
	auto r = parseBoxForm("Stage left\r\nflash\r\nblue\r\n");
	TEST_ASSERT_TRUE(r.config.has_value());
	TEST_ASSERT_EQUAL_STRING("Stage left", r.config->name.c_str());
	TEST_ASSERT_TRUE(r.config->look == OfflineLook::Flash);
	TEST_ASSERT_EQUAL_HEX8(kLedBlue, r.config->colour);
	TEST_ASSERT_TRUE(r.config->statusLight == Brightness::Normal); // older forms have no brightness lines
	TEST_ASSERT_EQUAL_STRING("Stage left\nflash\nblue\nnormal\nnormal\n", formatBoxForm(*r.config).c_str());

	r = parseBoxForm("Dark room\noff\nred\noff\ndim\n");
	TEST_ASSERT_TRUE(r.config.has_value());
	TEST_ASSERT_TRUE(r.config->statusLight == Brightness::Off);
	TEST_ASSERT_TRUE(r.config->muteMe == Brightness::Dim);
	TEST_ASSERT_EQUAL_STRING("Dark room\noff\nred\noff\ndim\n", formatBoxForm(*r.config).c_str());
	TEST_ASSERT_FALSE(parseBoxForm("x\noff\nred\nnormal\noff\n").config.has_value()); // the MuteMe can't be off
	TEST_ASSERT_FALSE(parseBoxForm("x\noff\nred\nbright\n").config.has_value());

	r = parseBoxForm("\noff\nred\n");
	TEST_ASSERT_TRUE(r.config.has_value());
	TEST_ASSERT_EQUAL_STRING("MuteMe box", displayName(*r.config).c_str());

	const char *bad[] = {"x\nsometimes\nred\n", "x\noff\norange\n", "tab\there\noff\nred\n",
						 "\xc3\xa9t\xc3\xa9\noff\nred\n", "123456789012345678901234567890123\noff\nred\n"};
	for (const char *body : bad) {
		r = parseBoxForm(body);
		TEST_ASSERT_FALSE_MESSAGE(r.config.has_value(), body);
		TEST_ASSERT_FALSE(r.error.empty());
	}
	for (int led = 1; led <= 7; led++) TEST_ASSERT_EQUAL_HEX8(led, *colourFromName(colourName(led)));
}

static void test_host_names() {
	BoxConfig config;
	const auto host = [&](const char *name) {
		config.name = name;
		return hostName(config);
	};
	TEST_ASSERT_EQUAL_STRING("muteme-box", host("").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-box", host("MuteMe box").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-stage-left", host("Stage left").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-foh-2", host("  FOH #2!! ").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-desk", host("MuteMe desk").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-orange", host("MuteMe-Orange").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-orange", host("muteme orange").c_str());
	TEST_ASSERT_EQUAL_STRING("muteme-box", host("!!!").c_str());
	const std::string longest = host("a very long name for one small box");
	TEST_ASSERT_TRUE(longest.size() <= 32);
	TEST_ASSERT_NOT_EQUAL('-', longest.back());
}

static void test_cleans_typed_addresses() {
	TEST_ASSERT_EQUAL_STRING("192.168.1.50", cleanHost(" 192.168.1.50\r\n")->c_str());
	TEST_ASSERT_EQUAL_STRING("show-pc.local", cleanHost("show-pc.local")->c_str());
	TEST_ASSERT_EQUAL_STRING("", cleanHost("  ")->c_str());
	for (const std::string bad : {"http://192.168.1.50", "192.168.1.50:16622", "two words", "<b>"}) {
		TEST_ASSERT_FALSE_MESSAGE(cleanHost(bad).has_value(), bad.c_str());
	}
	TEST_ASSERT_FALSE(cleanHost(std::string(64, 'a')).has_value());
}

// ---- Box address ---------------------------------------------------------------------------------

using Fb = AddressFallback;

static void test_fallback_after_30_s_without_dhcp() {
	Fb fb;
	TEST_ASSERT_TRUE(fb.tick(100000, false) == Fb::Action::None); // no cable: nothing to do
	fb.onLinkUp(1000);
	TEST_ASSERT_TRUE(fb.tick(1000 + Fb::kWaitMs - 1, false) == Fb::Action::None);
	TEST_ASSERT_TRUE(fb.tick(1000 + Fb::kWaitMs, false) == Fb::Action::UseFallback);
	TEST_ASSERT_TRUE(fb.onFallback());
	TEST_ASSERT_TRUE(fb.tick(1000 + Fb::kWaitMs + 1, false) == Fb::Action::None);
}

static void test_no_fallback_with_dhcp() {
	Fb fb;
	fb.onLinkUp(0);
	fb.onLease();
	TEST_ASSERT_TRUE(fb.tick(10 * Fb::kWaitMs, false) == Fb::Action::None);
	// The lease runs out and DHCP keeps trying by itself; give it the same time before falling back.
	fb.onLeaseLost(500000);
	TEST_ASSERT_TRUE(fb.tick(500000 + Fb::kWaitMs - 1, false) == Fb::Action::None);
	TEST_ASSERT_TRUE(fb.tick(500000 + Fb::kWaitMs, false) == Fb::Action::UseFallback);
}

static void test_looks_for_dhcp_again_only_when_idle() {
	Fb fb;
	fb.onLinkUp(0);
	uint32_t now = Fb::kWaitMs;
	TEST_ASSERT_TRUE(fb.tick(now, false) == Fb::Action::UseFallback);

	// Busy (Companion connected or someone on the page): never drop the address.
	for (int i = 0; i < 10; i++) TEST_ASSERT_TRUE(fb.tick(now += Fb::kProbeEveryMs, true) == Fb::Action::None);
	// A full quiet interval after it stops being busy.
	TEST_ASSERT_TRUE(fb.tick(now += Fb::kProbeEveryMs - 1, false) == Fb::Action::None);
	TEST_ASSERT_TRUE(fb.tick(now += 1, false) == Fb::Action::StartDhcp);
	TEST_ASSERT_FALSE(fb.onFallback());

	// Nothing answers: back to the fallback, and try again later.
	TEST_ASSERT_TRUE(fb.tick(now += Fb::kProbeForMs - 1, false) == Fb::Action::None);
	TEST_ASSERT_TRUE(fb.tick(now += 1, false) == Fb::Action::UseFallback);
	TEST_ASSERT_TRUE(fb.tick(now += Fb::kProbeEveryMs, false) == Fb::Action::StartDhcp);

	// This time DHCP answers: stay on it.
	fb.onLease();
	TEST_ASSERT_TRUE(fb.tick(now += Fb::kProbeForMs * 10, false) == Fb::Action::None);
	TEST_ASSERT_FALSE(fb.onFallback());
}

static void test_cable_pulled_on_fallback_starts_with_dhcp() {
	Fb fb;
	fb.onLinkUp(0);
	fb.tick(Fb::kWaitMs, false);
	TEST_ASSERT_TRUE(fb.onLinkDown() == Fb::Action::StartDhcp);
	TEST_ASSERT_TRUE(fb.tick(10 * Fb::kWaitMs, false) == Fb::Action::None); // no link, so no fallback
	fb.onLinkUp(1000000);
	TEST_ASSERT_TRUE(fb.tick(1000000 + Fb::kWaitMs, false) == Fb::Action::UseFallback);

	Fb leased;
	leased.onLinkUp(0);
	leased.onLease();
	TEST_ASSERT_TRUE(leased.onLinkDown() == Fb::Action::None);
}

static void test_reads_typed_addresses() {
	TEST_ASSERT_EQUAL_HEX32(0xc0a80064, *parseIpv4("192.168.0.100"));
	TEST_ASSERT_EQUAL_STRING("10.0.255.1", formatIpv4(*parseIpv4("10.0.255.1")).c_str());
	for (const char *bad : {"", "192.168.0", "192.168.0.256", "1.2.3.4.5", "1..2.3", "a.b.c.d", "192.168.0.1 ", "1234.1.1.1"}) {
		TEST_ASSERT_FALSE_MESSAGE(parseIpv4(bad).has_value(), bad);
	}
}

static void test_reads_the_network_form() {
	auto r = parseNetworkForm("dhcp\n\n\n");
	TEST_ASSERT_TRUE(r.config && r.config->dhcp);

	r = parseNetworkForm("static\r\n10.1.2.3\r\n255.255.0.0\r\n10.1.0.1\r\n");
	TEST_ASSERT_TRUE(r.config && !r.config->dhcp);
	TEST_ASSERT_EQUAL_HEX32(0x0a010203, r.config->ip);
	TEST_ASSERT_EQUAL_HEX32(0xffff0000, r.config->mask);
	TEST_ASSERT_EQUAL_HEX32(0x0a010001, r.config->gateway);
	TEST_ASSERT_EQUAL_STRING("static\n10.1.2.3\n255.255.0.0\n10.1.0.1\n", formatNetworkForm(*r.config).c_str());

	r = parseNetworkForm("static\n192.168.0.100\n255.255.255.0\n");
	TEST_ASSERT_TRUE(r.config && r.config->gateway == 0); // no gateway is fine on a closed network

	const char *bad[] = {
		"", "something\n", "static\nnot an ip\n255.255.255.0\n", "static\n192.168.0.100\n255.0.255.0\n",
		"static\n192.168.0.100\n0.0.0.0\n", "static\n192.168.0.100\n255.255.255.255\n",
		"static\n192.168.0.0\n255.255.255.0\n", "static\n192.168.0.255\n255.255.255.0\n",
		"static\n192.168.0.100\n255.255.255.0\n192.168.1.1\n", "static\n192.168.0.100\n255.255.255.0\n192.168.0.100\n",
	};
	for (const char *body : bad) {
		r = parseNetworkForm(body);
		TEST_ASSERT_FALSE_MESSAGE(r.config.has_value(), body);
		TEST_ASSERT_FALSE(r.error.empty());
	}
}

static void test_hold_the_muteme_to_reset() {
	HoldToReset reset;
	reset.onPressed(0); // before it appears: nothing
	TEST_ASSERT_FALSE(reset.tick(HoldToReset::kHoldMs * 2));

	reset.onAttached(6000);
	reset.onPressed(7000);
	reset.onReleased(); // let go too soon
	TEST_ASSERT_FALSE(reset.tick(7000 + HoldToReset::kHoldMs));
	reset.onPressed(8000);
	TEST_ASSERT_FALSE(reset.tick(8000 + HoldToReset::kHoldMs - 1));
	TEST_ASSERT_TRUE(reset.tick(8000 + HoldToReset::kHoldMs));
	TEST_ASSERT_FALSE(reset.tick(8000 + HoldToReset::kHoldMs + 1)); // once only
}

static void test_no_reset_outside_the_window() {
	HoldToReset reset;
	reset.onAttached(6000);
	reset.onPressed(6000 + HoldToReset::kWindowMs); // too late: a normal long press
	TEST_ASSERT_FALSE(reset.tick(6000 + HoldToReset::kWindowMs + HoldToReset::kHoldMs));

	HoldToReset replugged;
	replugged.onAttached(6000);
	replugged.onAttached(100000); // plugged in again later: the window doesn't reopen
	replugged.onPressed(100000);
	TEST_ASSERT_FALSE(replugged.tick(100000 + HoldToReset::kHoldMs));
}

void test_only_answers_to_its_own_host_names() {
	const std::string name = "muteme-orange";
	TEST_ASSERT_TRUE(isOwnHost("192.168.9.47", name));
	TEST_ASSERT_TRUE(isOwnHost("192.168.0.100:80", name));
	TEST_ASSERT_TRUE(isOwnHost("muteme-orange", name));
	TEST_ASSERT_TRUE(isOwnHost("MuteMe-Orange.local", name));
	TEST_ASSERT_TRUE(isOwnHost("muteme-orange.local.:8080", name));
	// A name someone else controls, however it is dressed up.
	TEST_ASSERT_FALSE(isOwnHost("evil.example", name));
	TEST_ASSERT_FALSE(isOwnHost("muteme-orange.evil.example", name));
	TEST_ASSERT_FALSE(isOwnHost("muteme-orange.local.evil.example", name));
	TEST_ASSERT_FALSE(isOwnHost("192.168.9.47.evil.example", name));
	TEST_ASSERT_FALSE(isOwnHost("muteme-blue.local", name));
	TEST_ASSERT_FALSE(isOwnHost("", name));
	TEST_ASSERT_FALSE(isOwnHost("[fe80::1]:80", name));
}

// The start of an image as ESP-IDF lays it out, for firmware_image.
static std::vector<uint8_t> imageStart(const char *project, uint16_t chip = 9, uint32_t magic = 0xabcd5432) {
	std::vector<uint8_t> bytes(firmware_image::kNeeded + 100, 0);
	bytes[0] = 0xe9;
	bytes[12] = chip & 0xff;
	bytes[13] = chip >> 8;
	for (int i = 0; i < 4; i++) bytes[32 + i] = (magic >> (8 * i)) & 0xff;
	for (size_t i = 0; project[i] && i < 32; i++) bytes[80 + i] = project[i];
	return bytes;
}

void test_accepts_only_this_projects_firmware() {
	const std::string us = "muteme-network-box";
	auto ok = imageStart("muteme-network-box");
	TEST_ASSERT_EQUAL_STRING("", firmware_image::problem(ok.data(), ok.size(), us).c_str());
	TEST_ASSERT_EQUAL_STRING("", firmware_image::problem(ok.data(), firmware_image::kNeeded, us).c_str());

	auto other = imageStart("ESP32-S3-ETH-demo");
	TEST_ASSERT_EQUAL_STRING("Firmware for something else (ESP32-S3-ETH-demo), not muteme-network-box",
							 firmware_image::problem(other.data(), other.size(), us).c_str());
	auto chip = imageStart("muteme-network-box", 0);
	TEST_ASSERT_EQUAL_STRING("Firmware for a different chip", firmware_image::problem(chip.data(), chip.size(), us).c_str());
	auto bootloader = imageStart("", 9, 0x50);
	TEST_ASSERT_EQUAL_STRING("Not an app (perhaps bootloader.bin or partitions.bin? Use firmware.bin)",
							 firmware_image::problem(bootloader.data(), bootloader.size(), us).c_str());
	auto text = std::vector<uint8_t>(200, 'x');
	TEST_ASSERT_EQUAL_STRING("Not a firmware file", firmware_image::problem(text.data(), text.size(), us).c_str());
	TEST_ASSERT_EQUAL_STRING("Not a firmware file", firmware_image::problem(ok.data(), 50, us).c_str());

	auto unnamed = imageStart("");
	TEST_ASSERT_EQUAL_STRING("Firmware for something else, not muteme-network-box",
							 firmware_image::problem(unnamed.data(), unnamed.size(), us).c_str());

	// A 32-character name has no terminator.
	auto full = imageStart("abcdefghijklmnopqrstuvwxyz012345");
	TEST_ASSERT_EQUAL_STRING("Firmware for something else (abcdefghijklmnopqrstuvwxyz012345), not muteme-network-box",
							 firmware_image::problem(full.data(), full.size(), us).c_str());
}

int main() {
	UNITY_BEGIN();
	RUN_TEST(test_colour_rounding);
	RUN_TEST(test_recognises_mutemes);
	RUN_TEST(test_holding_is_one_press);
	RUN_TEST(test_release_report_lost);
	RUN_TEST(test_touch_edge_cases);
	RUN_TEST(test_touch_survives_clock_wrap);
	RUN_TEST(test_parses_companions_conformance_cases);
	RUN_TEST(test_quoted_values_round_trip);
	RUN_TEST(test_parses_colours);
	RUN_TEST(test_base64);
	RUN_TEST(test_line_buffer);
	RUN_TEST(test_registers_one_key_with_a_colour);
	RUN_TEST(test_sends_press_and_release_once);
	RUN_TEST(test_follows_the_button_colour);
	RUN_TEST(test_identify_from_companion);
	RUN_TEST(test_keeps_the_connection_alive);
	RUN_TEST(test_gives_up_on_a_silent_connection);
	RUN_TEST(test_retries_registration_until_accepted);
	RUN_TEST(test_unplugging_the_muteme_removes_the_surface);
	RUN_TEST(test_reconnects_cleanly_while_held);
	RUN_TEST(test_led_follows_companion_and_identify);
	RUN_TEST(test_led_when_companion_does_not_have_the_surface);
	RUN_TEST(test_led_described_for_the_page);
	RUN_TEST(test_led_dims_all_but_identify);
	RUN_TEST(test_durations);
	RUN_TEST(test_setup_from_companion);
	RUN_TEST(test_reads_the_box_form);
	RUN_TEST(test_host_names);
	RUN_TEST(test_cleans_typed_addresses);
	RUN_TEST(test_fallback_after_30_s_without_dhcp);
	RUN_TEST(test_no_fallback_with_dhcp);
	RUN_TEST(test_looks_for_dhcp_again_only_when_idle);
	RUN_TEST(test_cable_pulled_on_fallback_starts_with_dhcp);
	RUN_TEST(test_reads_typed_addresses);
	RUN_TEST(test_reads_the_network_form);
	RUN_TEST(test_hold_the_muteme_to_reset);
	RUN_TEST(test_no_reset_outside_the_window);
	RUN_TEST(test_accepts_only_this_projects_firmware);
	RUN_TEST(test_only_answers_to_its_own_host_names);
	return UNITY_END();
}
