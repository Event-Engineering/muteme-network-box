// Waveshare ESP32-S3-ETH pins, from Waveshare's wiki (W5500 table and RGB LED demo).
#pragma once

#include "driver/gpio.h"

namespace board {

constexpr gpio_num_t kEthMosi = GPIO_NUM_11;
constexpr gpio_num_t kEthMiso = GPIO_NUM_12;
constexpr gpio_num_t kEthSclk = GPIO_NUM_13;
constexpr gpio_num_t kEthCs = GPIO_NUM_14;
constexpr gpio_num_t kEthInt = GPIO_NUM_10;
constexpr gpio_num_t kEthReset = GPIO_NUM_9;

constexpr gpio_num_t kStatusLed = GPIO_NUM_21;

// Low while pressed. Held during power-up it starts the chip's download mode instead.
constexpr gpio_num_t kBootButton = GPIO_NUM_0;

} // namespace board
