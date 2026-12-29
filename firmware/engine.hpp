#pragma once

#include "config.hpp"

struct Rgb { uint8_t r, g, b; };  // 0-255

struct LightFrame {
    Rgb lights[LIGHT_COUNT];
    uint8_t brightness;  // 0-31
};

Rgb mode_colour(uint16_t mode);

// Turns control changes into MIDI, and MIDI into button lights. Knows nothing
// about the hardware, so it runs unchanged in the PC tests.
class Engine {
public:
    // Queues one three-byte channel message. Returns false if there is no room,
    // in which case the engine tries again on the next tick.
    using Send = bool (*)(uint8_t status, uint8_t data1, uint8_t data2);

    Engine(const Config &config, Send send);

    const Config &config() const { return config_; }
    void set_config(const Config &config);
    bool set_control(uint8_t id, const ControlConfig &control);
    bool set_setting(uint8_t id, uint16_t value);

    // Call once per millisecond. `scan` is the 40-bit matrix state.
    void tick(uint32_t now_ms, uint64_t scan, bool push_down);
    void encoder_turn(int steps);

    void midi_in(uint8_t status, uint8_t data1, uint8_t data2);
    // The host went away, so its note-offs are never going to arrive.
    void host_gone();

    // Show a single light in white for a few seconds, to find its position.
    void locate_light(uint8_t light);

    LightFrame render() const;
    uint16_t mode() const { return mode_; }
    bool any_pressed() const;

private:
    static constexpr uint8_t PUSH_VOICE = CONTROL_COUNT;
    static constexpr uint8_t VOICE_COUNT = CONTROL_COUNT + 1;

    struct Voice {
        bool pressed;
        bool sounding;
        // What was actually sent, so the note-off matches even if the
        // transpose or configuration changes while the button is held.
        uint8_t channel;
        uint8_t note;
    };

    int voice_note(uint8_t voice) const;
    uint8_t voice_channel(uint8_t voice) const;
    void update_push(bool down);
    void set_mode(uint16_t mode);
    void reset_mode_value();
    void send_changes();
    uint8_t remote_velocity(uint8_t channel, int note) const;

    Config config_;
    Send send_;
    uint32_t now_ = 0;

    Voice voices_[VOICE_COUNT] = {};
    uint8_t remote_[16][128] = {};  // Velocity of each note the host holds

    uint16_t mode_;
    int velocity_;
    int transpose_ = 0;
    int bend_ = 0;        // -8192 to 8192
    int sent_bend_ = 0;
    uint8_t bend_channel_ = 0;
    int cc_ = 0;
    int sent_cc_ = 0;
    uint32_t bend_moved_ms_ = 0;

    bool push_down_ = false;
    bool push_handled_ = false;
    uint32_t push_start_ms_ = 0;

    bool flash_active_ = false;
    uint32_t flash_start_ms_ = 0;
    uint8_t located_light_ = NO_LIGHT;
    uint32_t locate_start_ms_ = 0;
};
