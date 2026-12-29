#pragma once

#include <cstddef>
#include <cstdint>

// Hardware-independent: this file is also compiled by the PC tests.

// 15 buttons and 4 joystick directions for each of two players.
constexpr uint8_t CONTROL_COUNT = 38;
// The Plasma chain has 32 positions of 4 LEDs each; one position lights one button.
constexpr uint8_t LIGHT_COUNT = 32;
constexpr uint8_t LEDS_PER_LIGHT = 4;
constexpr uint8_t NO_LIGHT = 0x7f;

// Colours are 7 bits per channel so they travel through SysEx unchanged.
struct ControlConfig {
    uint8_t channel;  // 0-15
    uint8_t note;     // 0-127
    uint8_t light;    // 0-31, or NO_LIGHT
    uint8_t r, g, b;  // 0-127
};

enum LedSource : uint16_t { LED_FROM_MIDI = 1, LED_FROM_BUTTONS = 2 };

enum EncoderMode : uint16_t {
    MODE_PITCH_BEND,
    MODE_VELOCITY,
    MODE_CC,
    MODE_TRANSPOSE,
    MODE_COUNT,
};

enum PushAction : uint16_t { PUSH_CHANGES_MODE, PUSH_PLAYS_NOTE };

// The numeric values are the SysEx setting IDs. Append only.
enum Setting : uint8_t {
    SET_LED_SOURCE,        // Bitmask of LedSource; 0 = lights off
    SET_LED_BRIGHTNESS,    // APA102 global brightness, 0-31
    SET_LED_VELOCITY,      // 1 = velocity controls brightness
    SET_LED_OMNI,          // 1 = notes on any channel light the button
    SET_LED_IDLE,          // Glow of an inactive button, 0-127
    SET_VELOCITY,          // Note-on velocity, 1-127
    SET_ENCODER_MODE,      // EncoderMode
    SET_ENCODER_CHANNEL,   // Channel for pitch bend, CC and the push note
    SET_BEND_STEP,         // Pitch bend per detent, 1-8192
    SET_BEND_RETURN_MS,    // Time until the bend recentres; 0 = stay put
    SET_CC_NUMBER,         // 0-119
    SET_CC_STEP,           // 1-64
    SET_VELOCITY_STEP,     // 1-64
    SET_PUSH_ACTION,       // PushAction
    SET_PUSH_NOTE,         // 0-127
    SET_ENCODER_REVERSE,   // 1 = swap directions
    SET_MODE_FLASH,        // 1 = flash the buttons when the mode changes
    SETTING_COUNT,
};

struct Config {
    ControlConfig controls[CONTROL_COUNT];
    uint16_t settings[SETTING_COUNT];
};

Config default_config();
bool setting_valid(uint8_t id, uint16_t value);
bool control_valid(const ControlConfig &control);
bool config_valid(const Config &config);

// Position of each control in the 40-bit matrix scan.
extern const uint8_t CONTROL_SCAN_BIT[CONTROL_COUNT];
