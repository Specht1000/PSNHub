// Pin map: must match hardware/core-board and docs/hardware/pcb-spec.md.
#pragma once
#include <stdint.h>

namespace pins {

// Analog sticks (ADC1 only: ADC2 conflicts with Wi-Fi).
constexpr uint8_t LSTICK_X = 4;
constexpr uint8_t LSTICK_Y = 5;
constexpr uint8_t RSTICK_X = 6;
constexpr uint8_t RSTICK_Y = 7;

// Buttons: active-low, internal pull-ups.
constexpr uint8_t DPAD_UP    = 8;
constexpr uint8_t DPAD_DOWN  = 9;
constexpr uint8_t DPAD_LEFT  = 10;
constexpr uint8_t DPAD_RIGHT = 11;
constexpr uint8_t BTN_L1     = 12;
constexpr uint8_t BTN_L2     = 13;
constexpr uint8_t BTN_L3     = 14;
constexpr uint8_t BTN_SELECT = 15;
constexpr uint8_t BTN_SOUTH  = 16;
constexpr uint8_t BTN_EAST   = 17;
constexpr uint8_t BTN_WEST   = 18;
constexpr uint8_t BTN_NORTH  = 21;
constexpr uint8_t BTN_R1     = 39;
constexpr uint8_t BTN_R2     = 40;
constexpr uint8_t BTN_R3     = 41;
constexpr uint8_t BTN_START  = 1;
constexpr uint8_t BTN_HOME   = 2;

// WS2812B data, through the 74AHCT1G125 buffer.
constexpr uint8_t LED_DATA = 47;
constexpr uint8_t LED_COUNT = 3;

}  // namespace pins
