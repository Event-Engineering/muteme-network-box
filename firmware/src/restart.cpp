#include "restart.h"

#include "esp_attr.h"
#include "esp_system.h"
#include "esp_timer.h"

namespace restart {

namespace {

constexpr uint32_t kMagic = 0x4d4d5242; // marks the RTC words as written by this firmware

// Kept through a software restart, not a power cut.
RTC_NOINIT_ATTR uint32_t storedMagic;
RTC_NOINIT_ATTR uint32_t storedWhy;

uint32_t why = 0; // ours, from before the last restart, or 0

const char *ourReason(uint32_t value) {
	switch (static_cast<Why>(value)) {
	case Why::Settings:
		return "the address was changed on the page";
	case Why::Update:
		return "firmware update";
	case Why::NetworkReset:
		return "network reset";
	case Why::Page:
		return "restarted from the page";
	case Why::AllReset:
		return "all settings reset from the page";
	}
	return "restarted by the firmware";
}

void mark(Why reason) {
	storedWhy = static_cast<uint32_t>(reason);
	storedMagic = kMagic;
}

} // namespace

void begin() {
	if (storedMagic == kMagic) why = storedWhy;
	storedMagic = 0;
}

void now(Why reason) {
	mark(reason);
	esp_restart();
}

void soon(Why reason) {
	static Why pending;
	pending = reason;
	esp_timer_create_args_t timer = {};
	timer.callback = [](void *) { now(pending); };
	timer.name = "restart";
	esp_timer_handle_t handle;
	if (esp_timer_create(&timer, &handle) == ESP_OK) esp_timer_start_once(handle, 1000 * 1000);
}

std::string lastReason() {
	switch (esp_reset_reason()) {
	case ESP_RST_POWERON:
		return "power on";
	case ESP_RST_EXT:
		return "reset pin";
	case ESP_RST_SW:
		return ourReason(why);
	case ESP_RST_PANIC:
		return "crash";
	case ESP_RST_INT_WDT:
	case ESP_RST_TASK_WDT:
	case ESP_RST_WDT:
		return "watchdog: the firmware stopped responding";
	case ESP_RST_BROWNOUT:
		return "brownout: the power dipped";
	case ESP_RST_USB:
		return "USB";
	case ESP_RST_JTAG:
		return "JTAG";
	case ESP_RST_PWR_GLITCH:
		return "power glitch";
	case ESP_RST_CPU_LOCKUP:
		return "CPU lockup";
	default:
		return "unknown (" + std::to_string(static_cast<int>(esp_reset_reason())) + ")";
	}
}

} // namespace restart
