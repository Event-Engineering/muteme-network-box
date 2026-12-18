#include "log_buffer.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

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

std::string read(size_t from, size_t &next) {
	std::string text;
	next = from;
	if (!mutex) return text;
	xSemaphoreTake(mutex, portMAX_DELAY);
	const size_t oldest = written - std::min(written, kSize);
	if (from > written || from < oldest) from = oldest;
	// At most two pieces: up to the end of the buffer, then from its start.
	const size_t start = from % kSize, length = written - from, first = std::min(length, kSize - start);
	text.resize(length);
	memcpy(text.data(), buffer + start, first);
	memcpy(text.data() + first, buffer, length - first);
	next = written;
	xSemaphoreGive(mutex);
	return text;
}

} // namespace log_buffer
