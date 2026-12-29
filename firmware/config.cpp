#include "config.hpp"

// Order for each player: A, B, X, Y, Start, Select, L1, R1, L2, R2, L3, R3,
// Hotkey, X1, X2, Up, Down, Left, Right.
// Values are byte * 8 + bit, from BUTTONS.md in picade-max-input-utils.
const uint8_t CONTROL_SCAN_BIT[CONTROL_COUNT] = {
     1,  2,  3,  8,  0, 17,  9, 11, 10, 16, 18, 19, 24, 25, 26, 32, 33, 35, 34,
    23, 28, 29, 30, 22, 12,  4,  6,  5,  7, 13, 14, 15, 20, 21, 36, 37, 39, 38,
};

namespace {
// Plasma chain positions, in the same order. Joysticks have no light.
constexpr uint8_t DEFAULT_LIGHTS[CONTROL_COUNT] = {
    13, 11, 9, 7, 14, 10, 12, 8, 15, 18, 16, 17, 24, 29, 26,
    NO_LIGHT, NO_LIGHT, NO_LIGHT, NO_LIGHT,
    6, 4, 2, 0, 19, 3, 5, 1, 20, 23, 21, 22, 25, 28, 27,
    NO_LIGHT, NO_LIGHT, NO_LIGHT, NO_LIGHT,
};

constexpr uint8_t FIRST_NOTE = 36;

struct SettingInfo { uint16_t min, max, initial; };

constexpr SettingInfo SETTINGS[SETTING_COUNT] = {
    {0, 3, LED_FROM_MIDI | LED_FROM_BUTTONS},  // SET_LED_SOURCE
    {0, 31, 10},                               // SET_LED_BRIGHTNESS
    {0, 1, 1},                                 // SET_LED_VELOCITY
    {0, 1, 1},                                 // SET_LED_OMNI
    {0, 127, 0},                               // SET_LED_IDLE
    {1, 127, 100},                             // SET_VELOCITY
    {0, MODE_COUNT - 1, MODE_PITCH_BEND},      // SET_ENCODER_MODE
    {0, 15, 0},                                // SET_ENCODER_CHANNEL
    {1, 8192, 1024},                           // SET_BEND_STEP
    {0, 10000, 400},                           // SET_BEND_RETURN_MS
    {0, 119, 1},                               // SET_CC_NUMBER
    {1, 64, 4},                                // SET_CC_STEP
    {1, 64, 4},                                // SET_VELOCITY_STEP
    {0, 1, PUSH_CHANGES_MODE},                 // SET_PUSH_ACTION
    {0, 127, 35},                              // SET_PUSH_NOTE
    {0, 1, 0},                                 // SET_ENCODER_REVERSE
    {0, 1, 1},                                 // SET_MODE_FLASH
};
} // namespace

Config default_config() {
    Config config = {};
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        const bool player1 = i < CONTROL_COUNT / 2;
        config.controls[i] = {
            0, static_cast<uint8_t>(FIRST_NOTE + i), DEFAULT_LIGHTS[i],
            static_cast<uint8_t>(player1 ? 0 : 127),
            static_cast<uint8_t>(player1 ? 90 : 20),
            static_cast<uint8_t>(player1 ? 127 : 70),
        };
    }
    for (uint8_t i = 0; i < SETTING_COUNT; i++) config.settings[i] = SETTINGS[i].initial;
    return config;
}

bool setting_valid(uint8_t id, uint16_t value) {
    return id < SETTING_COUNT && value >= SETTINGS[id].min && value <= SETTINGS[id].max;
}

bool control_valid(const ControlConfig &c) {
    return c.channel < 16 && c.note < 128
        && (c.light < LIGHT_COUNT || c.light == NO_LIGHT)
        && c.r < 128 && c.g < 128 && c.b < 128;
}

bool config_valid(const Config &config) {
    for (const auto &control : config.controls) {
        if (!control_valid(control)) return false;
    }
    for (uint8_t i = 0; i < SETTING_COUNT; i++) {
        if (!setting_valid(i, config.settings[i])) return false;
    }
    return true;
}
