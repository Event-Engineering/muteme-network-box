#include "log_buffer.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace log_buffer {

namespace {

constexpr size_t kSize = 16 * 1024;
constexpr size_t kMaxLine = 256;

char buffer[kSize];
size_t written = 0; // total ever written; the position is this modulo kSize
SemaphoreHandle_t mutex;
vprintf_like_t console;

int capture(const char *format, va_list args) {
	va_list copy;
	va_copy(copy, args);
	char line[kMaxLine];
	const int length = std::min<int>(vsnprintf(line, sizeof line, format, copy), sizeof line - 1);
	va_end(copy);

	// Never hold up the code that is logging.
	if (length > 0 && xSemaphoreTake(mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
		for (int i = 0; i < length; i++) buffer[written++ % kSize] = line[i];
		xSemaphoreGive(mutex);
	}
	return console(format, args);
}

} // namespace

void start() {
	mutex = xSemaphoreCreateMutex();
	if (mutex) console = esp_log_set_vprintf(capture);
}

std::string read() {
	std::string text;
	if (!mutex) return text;
	const size_t capacity = kSize;
	text.reserve(capacity);
	xSemaphoreTake(mutex, portMAX_DELAY);
	const size_t length = std::min(written, capacity);
	for (size_t i = written - length; i < written; i++) text += buffer[i % kSize];
	xSemaphoreGive(mutex);
	return text;
}

} // namespace log_buffer
