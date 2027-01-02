#include "engine.hpp"

#include <algorithm>
#include <cstring>

namespace {
constexpr uint32_t LONG_PRESS_MS = 600;
constexpr uint32_t MODE_FLASH_MS = 200;
constexpr uint32_t LOCATE_MS = 3000;
constexpr int MAX_TRANSPOSE = 48;

// Keeps the whole device inside its 500 mA USB budget. An APA102 draws roughly
// 12 mA per colour channel at full output.
constexpr uint32_t LED_BUDGET_MA = 350;
constexpr uint32_t MA_PER_CHANNEL = 12;

constexpr uint8_t NOTE_OFF = 0x80;
constexpr uint8_t NOTE_ON = 0x90;
constexpr uint8_t CONTROL_CHANGE = 0xb0;
constexpr uint8_t PITCH_BEND = 0xe0;
constexpr uint8_t CC_ALL_SOUND_OFF = 120;
constexpr uint8_t CC_ALL_NOTES_OFF = 123;

int clamp(int value, int low, int high) { return std::min(std::max(value, low), high); }
int bend_to_wire(int bend) { return std::min(bend, 8191) + 8192; }

// Perceptually linear gamma (γ ≈ 2.2) mapping 7-bit velocity (1..127) to LED
// intensity (12..127) so soft notes stay clearly visible while loud notes pop.
int gamma_level(int velocity) {
    if (velocity <= 0) return 0;
    const uint32_t v = static_cast<uint32_t>(clamp(velocity, 1, 127));
    // Smooth quadratic-cubic blend approximating x^2.2 in integer math:
    // (v^2 / 127) scaled into [12, 127].
    const uint32_t curved = (v * v + 63) / 127;
    return static_cast<int>(12 + curved * 115 / 127);
}
} // namespace

Rgb mode_colour(uint16_t mode) {
    switch (mode) {
        case MODE_PITCH_BEND: return {0, 60, 255};
        case MODE_VELOCITY:   return {0, 255, 30};
        case MODE_CC:         return {200, 0, 255};
        default:              return {255, 120, 0};
    }
}

Engine::Engine(const Config &config, Send send) : send_(send) { set_config(config); }

void Engine::set_config(const Config &config) {
    config_ = config;
    mode_ = config.settings[SET_ENCODER_MODE];
    velocity_ = config.settings[SET_VELOCITY];
}

bool Engine::set_control(uint8_t id, const ControlConfig &control) {
    if (id >= CONTROL_COUNT || !control_valid(control)) return false;
    config_.controls[id] = control;
    return true;
}

bool Engine::set_setting(uint8_t id, uint16_t value) {
    if (!setting_valid(id, value)) return false;
    config_.settings[id] = value;
    if (id == SET_VELOCITY) velocity_ = value;
    if (id == SET_ENCODER_MODE) set_mode(value);
    return true;
}

int Engine::voice_note(uint8_t voice) const {
    const Voice &v = voices_[voice];
    if (v.sounding) return v.note;
    if (voice == PUSH_VOICE) return config_.settings[SET_PUSH_NOTE];
    return config_.controls[voice].note + transpose_;
}

uint8_t Engine::voice_channel(uint8_t voice) const {
    const Voice &v = voices_[voice];
    if (v.sounding) return v.channel;
    if (voice == PUSH_VOICE) return static_cast<uint8_t>(config_.settings[SET_ENCODER_CHANNEL]);
    return config_.controls[voice].channel;
}

void Engine::tick(uint32_t now_ms, uint64_t scan, bool push_down) {
    now_ = now_ms;
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        voices_[i].pressed = (scan >> CONTROL_SCAN_BIT[i]) & 1;
    }
    update_push(push_down);

    const uint16_t return_ms = config_.settings[SET_BEND_RETURN_MS];
    if (bend_ != 0 && return_ms != 0 && now_ - bend_moved_ms_ >= return_ms) bend_ = 0;
    if (flash_active_ && now_ - flash_start_ms_ >= MODE_FLASH_MS) flash_active_ = false;
    if (located_light_ != NO_LIGHT && now_ - locate_start_ms_ >= LOCATE_MS) located_light_ = NO_LIGHT;

    send_changes();
}

void Engine::update_push(bool down) {
    const bool plays_note = config_.settings[SET_PUSH_ACTION] == PUSH_PLAYS_NOTE;
    voices_[PUSH_VOICE].pressed = down && plays_note;

    if (down && !push_down_) {
        push_start_ms_ = now_;
        push_handled_ = plays_note;
    } else if (down && !push_handled_ && now_ - push_start_ms_ >= LONG_PRESS_MS) {
        reset_mode_value();
        push_handled_ = true;
    } else if (!down && push_down_ && !push_handled_) {
        set_mode((mode_ + 1) % MODE_COUNT);
    }
    push_down_ = down;
}

void Engine::set_mode(uint16_t mode) {
    mode_ = mode;
    flash_active_ = config_.settings[SET_MODE_FLASH];
    flash_start_ms_ = now_;
}

void Engine::reset_mode_value() {
    switch (mode_) {
        case MODE_PITCH_BEND: bend_ = 0; break;
        case MODE_VELOCITY:   velocity_ = config_.settings[SET_VELOCITY]; break;
        case MODE_CC:         cc_ = 0; break;
        default:              transpose_ = 0; break;
    }
}

void Engine::encoder_turn(int steps) {
    if (config_.settings[SET_ENCODER_REVERSE]) steps = -steps;
    switch (mode_) {
        case MODE_PITCH_BEND:
            bend_ = clamp(bend_ + steps * config_.settings[SET_BEND_STEP], -8192, 8192);
            bend_moved_ms_ = now_;
            break;
        case MODE_VELOCITY:
            velocity_ = clamp(velocity_ + steps * config_.settings[SET_VELOCITY_STEP], 1, 127);
            break;
        case MODE_CC:
            cc_ = clamp(cc_ + steps * config_.settings[SET_CC_STEP], 0, 127);
            break;
        default:
            transpose_ = clamp(transpose_ + steps, -MAX_TRANSPOSE, MAX_TRANSPOSE);
            break;
    }
}

// Compares what the host has been told with the current state and sends the
// difference. A message that does not fit stays pending, so a full USB buffer
// can delay a note-off but never lose it.
void Engine::send_changes() {
    for (uint8_t i = 0; i < VOICE_COUNT; i++) {
        Voice &v = voices_[i];
        if (v.pressed == v.sounding) continue;
        if (v.sounding) {
            if (!send_(NOTE_OFF | v.channel, v.note, 0)) return;
            v.sounding = false;
        } else {
            const int note = voice_note(i);
            const uint8_t channel = voice_channel(i);
            if (note < 0 || note > 127) continue;
            if (!send_(NOTE_ON | channel, static_cast<uint8_t>(note), static_cast<uint8_t>(velocity_))) return;
            v = {true, true, channel, static_cast<uint8_t>(note)};
        }
    }

    const uint8_t channel = static_cast<uint8_t>(config_.settings[SET_ENCODER_CHANNEL]);
    // A bent channel has to be recentred before the dial moves to another one.
    if (sent_bend_ == 0) bend_channel_ = channel;
    if (bend_ != sent_bend_) {
        const int wire = bend_to_wire(bend_);
        if (!send_(PITCH_BEND | bend_channel_, wire & 0x7f, wire >> 7)) return;
        sent_bend_ = bend_;
    }
    if (cc_ != sent_cc_) {
        const uint8_t number = static_cast<uint8_t>(config_.settings[SET_CC_NUMBER]);
        if (!send_(CONTROL_CHANGE | channel, number, static_cast<uint8_t>(cc_))) return;
        sent_cc_ = cc_;
    }
}

void Engine::midi_in(uint8_t status, uint8_t data1, uint8_t data2) {
    const uint8_t channel = status & 0x0f;
    data1 &= 0x7f;
    data2 &= 0x7f;
    switch (status & 0xf0) {
        case NOTE_ON:  remote_[channel][data1] = data2; break;  // Velocity 0 = off
        case NOTE_OFF: remote_[channel][data1] = 0; break;
        case CONTROL_CHANGE:
            // 123-127 all imply "all notes off"
            if (data1 == CC_ALL_SOUND_OFF || data1 >= CC_ALL_NOTES_OFF) {
                memset(remote_[channel], 0, sizeof(remote_[channel]));
            }
            break;
        default: break;
    }
}

void Engine::host_gone() { memset(remote_, 0, sizeof(remote_)); }

void Engine::locate_light(uint8_t light) {
    located_light_ = light;
    locate_start_ms_ = now_;
}

bool Engine::any_pressed() const {
    for (const auto &v : voices_) {
        if (v.pressed) return true;
    }
    return push_down_;
}

uint8_t Engine::remote_velocity(uint8_t channel, int note) const {
    if (note < 0 || note > 127) return 0;
    if (!config_.settings[SET_LED_OMNI]) return remote_[channel][note];
    uint8_t highest = 0;
    for (const auto &notes : remote_) highest = std::max(highest, notes[note]);
    return highest;
}

LightFrame Engine::render() const {
    LightFrame frame = {};
    frame.brightness = static_cast<uint8_t>(config_.settings[SET_LED_BRIGHTNESS]);

    const uint16_t source = config_.settings[SET_LED_SOURCE];
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        const ControlConfig &c = config_.controls[i];
        if (c.light >= LIGHT_COUNT || source == 0) continue;

        int level = 0;
        if (source & LED_FROM_MIDI) level = remote_velocity(voice_channel(i), voice_note(i));
        if ((source & LED_FROM_BUTTONS) && voices_[i].pressed) level = std::max(level, velocity_);
        if (level > 0) {
            level = config_.settings[SET_LED_VELOCITY] ? gamma_level(level) : 127;
        }
        level = std::max<int>(level, config_.settings[SET_LED_IDLE]);

        // Several controls may share a light; the brightest wins.
        Rgb &out = frame.lights[c.light];
        out.r = std::max<uint8_t>(out.r, static_cast<uint8_t>(c.r * 2 * level / 127));
        out.g = std::max<uint8_t>(out.g, static_cast<uint8_t>(c.g * 2 * level / 127));
        out.b = std::max<uint8_t>(out.b, static_cast<uint8_t>(c.b * 2 * level / 127));
    }

    if (flash_active_ && source != 0) {
        for (auto &light : frame.lights) light = mode_colour(mode_);
    }
    if (located_light_ < LIGHT_COUNT) {
        memset(frame.lights, 0, sizeof(frame.lights));
        frame.lights[located_light_] = {255, 255, 255};
        frame.brightness = std::max<uint8_t>(frame.brightness, 8);
    }

    uint32_t sum = 0;
    for (const auto &light : frame.lights) sum += light.r + light.g + light.b;
    const uint32_t wanted = sum * LEDS_PER_LIGHT * MA_PER_CHANNEL * frame.brightness;
    const uint32_t limit = LED_BUDGET_MA * 255 * 31;
    if (wanted > limit) {
        for (auto &light : frame.lights) {
            light.r = static_cast<uint8_t>(uint64_t(light.r) * limit / wanted);
            light.g = static_cast<uint8_t>(uint64_t(light.g) * limit / wanted);
            light.b = static_cast<uint8_t>(uint64_t(light.b) * limit / wanted);
        }
    }
    return frame;
}
