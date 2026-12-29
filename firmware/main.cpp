#include "engine.hpp"
#include "picade.hpp"
#include "plasma.hpp"
#include "storage.hpp"
#include "sysex.hpp"

#include "hardware/pwm.h"
#include "pico/bootrom.h"
#include "pico/stdlib.h"
#include "tusb.h"

extern "C" void usb_serial_init(void);

namespace {
constexpr uint STATUS_LED_PINS[] = {17, 18, 19};  // R, G, B, active low
constexpr uint32_t LIGHT_REFRESH_MS = 10;
constexpr int MAX_PACKETS_PER_LOOP = 32;

SysexReply reply = {};
uint8_t reply_offset = 0;

void status_led_init() {
    for (uint pin : STATUS_LED_PINS) {
        const uint slice = pwm_gpio_to_slice_num(pin);
        pwm_set_wrap(slice, 255);
        pwm_set_gpio_level(pin, 255);
        pwm_set_enabled(slice, true);
        gpio_set_outover(pin, GPIO_OVERRIDE_NORMAL);
        gpio_set_function(pin, GPIO_FUNC_PWM);
    }
}

// Shows the dial mode, brighter while anything is pressed.
void status_led_show(const Rgb &colour, bool bright) {
    const uint8_t levels[] = {colour.r, colour.g, colour.b};
    for (uint i = 0; i < 3; i++) {
        pwm_set_gpio_level(STATUS_LED_PINS[i], 255 - levels[i] / (bright ? 1 : 8));
    }
}

bool send_message(uint8_t status, uint8_t data1, uint8_t data2) {
    // Channel messages must not land in the middle of a SysEx reply.
    if (reply.length != 0) return false;
    const uint8_t packet[4] = {static_cast<uint8_t>(status >> 4), status, data1, data2};
    return tud_midi_packet_write(packet);
}

void send_reply() {
    while (reply.length != 0) {
        uint8_t packet[4];
        uint8_t next = reply_offset;
        next_sysex_packet(reply, next, packet);
        if (!tud_midi_packet_write(packet)) return;
        reply_offset = next;
        if (reply_offset >= reply.length) reply.length = 0;
    }
}

void enter_bootloader() {
    // Let the acknowledgement out first.
    const absolute_time_t deadline = make_timeout_time_ms(50);
    while (!time_reached(deadline)) {
        send_reply();
        tud_task();
    }
    reset_usb_boot(0, 0);
}

void receive_midi(Engine &engine) {
    static SysexReceiver sysex;
    uint8_t packet[4];
    for (int i = 0; i < MAX_PACKETS_PER_LOOP && tud_midi_packet_read(packet); i++) {
        const uint8_t code = packet[0] & 0x0f;
        if (code >= 0x8 && code <= 0xe) {
            engine.midi_in(packet[1], packet[2], packet[3]);
        } else if (sysex.feed(packet)) {
            SysexReply result = handle_sysex(engine, sysex.data(), sysex.length());
            const SysexAction action = result.action;
            if (action == SysexAction::SAVE) result = save_reply(storage_save(engine.config()));
            // If the host is not collecting replies, drop them rather than block.
            if (reply.length == 0 && result.length != 0) {
                reply = result;
                reply_offset = 0;
                send_reply();
            }
            if (action == SysexAction::BOOTLOADER) enter_bootloader();
        }
    }
}
} // namespace

int main() {
    static Engine engine(storage_load(), send_message);

    status_led_init();
    usb_serial_init();
    tud_init(BOARD_TUD_RHPORT);
    picade_init();
    plasma_init();

    uint32_t last_tick = to_ms_since_boot(get_absolute_time());
    uint32_t last_lights = last_tick;

    while (true) {
        tud_task();
        receive_midi(engine);
        send_reply();

        const int steps = picade_read_encoder();
        if (steps != 0) engine.encoder_turn(steps);

        const uint32_t now = to_ms_since_boot(get_absolute_time());
        if (now == last_tick) continue;
        last_tick = now;

        // Notes lit by the host would stay lit for ever once it stops talking.
        const bool asleep = tud_connected() && tud_suspended();
        if (asleep || !tud_mounted()) engine.host_gone();
        if (!tud_mounted()) reply.length = 0;

        engine.tick(now, picade_read_buttons(), picade_read_push());

        if (now - last_lights >= LIGHT_REFRESH_MS) {
            last_lights = now;
            plasma_show(asleep ? LightFrame{} : engine.render());
            status_led_show(asleep ? Rgb{} : mode_colour(engine.mode()), engine.any_pressed());
        }
    }
}
