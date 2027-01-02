#include <cstdio>
#include <set>
#include <vector>

#include "sysex.hpp"
#include "version.h"

using Bytes = std::vector<uint8_t>;

static int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); failures++; } } while (0)

static std::vector<Bytes> sent;
static bool usb_full = false;

static bool send(uint8_t status, uint8_t data1, uint8_t data2) {
    if (usb_full) return false;
    sent.push_back({status, data1, data2});
    return true;
}

struct Rig {
    Engine engine{default_config(), send};
    uint32_t now = 1000;
    uint64_t scan = 0;
    bool push = false;

    Rig() { sent.clear(); usb_full = false; engine.tick(now, 0, false); }
    void run(uint32_t ms = 1) { while (ms--) engine.tick(++now, scan, push); }
    void press(uint8_t id) { scan |= 1ull << CONTROL_SCAN_BIT[id]; run(); }
    void release(uint8_t id) { scan &= ~(1ull << CONTROL_SCAN_BIT[id]); run(); }
    void click() { push = true; run(20); push = false; run(); }
    void turn(int steps) { engine.encoder_turn(steps); run(); }
    std::vector<Bytes> take() { auto result = sent; sent.clear(); return result; }
    Bytes sysex(Bytes body) {
        Bytes message = {0xf0, 0x7d, 'P', 'M'};
        message.insert(message.end(), body.begin(), body.end());
        message.push_back(0xf7);
        const SysexReply r = handle_sysex(engine, message.data(), static_cast<uint8_t>(message.size()));
        return r.length ? Bytes(r.data + 4, r.data + r.length - 1) : Bytes{};
    }
    bool lit(uint8_t id) const {
        const Rgb c = engine.render().lights[engine.config().controls[id].light];
        return c.r || c.g || c.b;
    }
};

static void test_defaults() {
    CHECK(config_valid(default_config()));
    std::set<int> bits, notes, lights;
    int lit = 0;
    const Config config = default_config();
    for (int i = 0; i < CONTROL_COUNT; i++) {
        bits.insert(CONTROL_SCAN_BIT[i]);
        notes.insert(config.controls[i].note);
        if (config.controls[i].light != NO_LIGHT) { lights.insert(config.controls[i].light); lit++; }
    }
    CHECK(bits.size() == CONTROL_COUNT && *bits.rbegin() < 40);
    CHECK(notes.size() == CONTROL_COUNT);
    CHECK(lit == 30 && lights.size() == 30);
}

static void test_every_control_plays() {
    Rig rig;
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        const uint8_t note = 36 + i;
        rig.press(i);
        rig.run(5);
        rig.release(i);
        CHECK((rig.take() == std::vector<Bytes>{{0x90, note, 100}, {0x80, note, 0}}));
    }
}

static void test_full_usb_buffer_never_strands_a_note() {
    Rig rig;
    rig.press(0);
    rig.take();
    usb_full = true;
    rig.release(0);
    rig.run(10);
    usb_full = false;
    rig.run(10);
    CHECK((rig.take() == std::vector<Bytes>{{0x80, 36, 0}}));
}

static void test_pitch_bend() {
    Rig rig;
    rig.turn(1);
    CHECK((rig.take() == std::vector<Bytes>{{0xe0, 0, 72}}));
    rig.turn(20);
    CHECK((rig.take() == std::vector<Bytes>{{0xe0, 0x7f, 0x7f}}));
    rig.run(398);
    CHECK(rig.take().empty());
    rig.run(5);
    CHECK((rig.take() == std::vector<Bytes>{{0xe0, 0, 64}}));
    rig.turn(-20);
    CHECK((rig.take() == std::vector<Bytes>{{0xe0, 0, 0}}));

    // Moving the dial to another channel recentres the old one.
    rig.engine.set_setting(SET_ENCODER_CHANNEL, 3);
    rig.run(500);
    CHECK((rig.take() == std::vector<Bytes>{{0xe0, 0, 64}}));
    rig.turn(1);
    CHECK((rig.take() == std::vector<Bytes>{{0xe3, 0, 72}}));

    // With the return disabled the bend stays until a long press.
    rig.run(500);
    rig.take();
    rig.engine.set_setting(SET_BEND_RETURN_MS, 0);
    rig.turn(1);
    rig.run(5000);
    CHECK(rig.take().size() == 1);
    rig.push = true;
    rig.run(700);
    rig.push = false;
    rig.run();
    CHECK((rig.take() == std::vector<Bytes>{{0xe3, 0, 64}}));
    CHECK(rig.engine.mode() == MODE_PITCH_BEND);
}

static void test_other_modes() {
    Rig rig;
    rig.click();
    CHECK(rig.engine.mode() == MODE_VELOCITY);
    rig.turn(-5);
    rig.press(0);
    rig.release(0);
    CHECK((rig.take() == std::vector<Bytes>{{0x90, 36, 80}, {0x80, 36, 0}}));

    rig.click();
    CHECK(rig.engine.mode() == MODE_CC);
    rig.turn(3);
    CHECK((rig.take() == std::vector<Bytes>{{0xb0, 1, 12}}));

    rig.click();
    CHECK(rig.engine.mode() == MODE_TRANSPOSE);
    rig.press(0);
    rig.turn(12);
    rig.release(0);  // The note-off matches the note-on, not the new transpose.
    rig.press(0);
    rig.release(0);
    CHECK((rig.take() == std::vector<Bytes>{{0x90, 36, 80}, {0x80, 36, 0}, {0x90, 48, 80}, {0x80, 48, 0}}));

    rig.click();
    CHECK(rig.engine.mode() == MODE_PITCH_BEND);
}

static void test_push_as_note() {
    Rig rig;
    rig.engine.set_setting(SET_PUSH_ACTION, PUSH_PLAYS_NOTE);
    rig.click();
    CHECK((rig.take() == std::vector<Bytes>{{0x90, 35, 100}, {0x80, 35, 0}}));
    CHECK(rig.engine.mode() == MODE_PITCH_BEND);
}

static void test_lights() {
    Rig rig;
    CHECK(!rig.lit(0));
    rig.engine.midi_in(0x95, 36, 127);
    CHECK(rig.lit(0) && !rig.lit(1));
    const uint8_t loud = rig.engine.render().lights[13].b;
    rig.engine.midi_in(0x95, 36, 10);
    CHECK(rig.engine.render().lights[13].b < loud);
    rig.engine.midi_in(0x85, 36, 0);
    CHECK(!rig.lit(0));

    rig.engine.midi_in(0x90, 36, 100);
    rig.engine.midi_in(0x90, 36, 0);
    CHECK(!rig.lit(0));
    rig.engine.midi_in(0x90, 36, 100);
    rig.engine.midi_in(0xb0, 123, 0);
    CHECK(!rig.lit(0));
    rig.engine.midi_in(0x90, 36, 100);
    rig.engine.host_gone();
    CHECK(!rig.lit(0));

    rig.engine.set_setting(SET_LED_OMNI, 0);
    rig.engine.midi_in(0x95, 36, 100);
    CHECK(!rig.lit(0));

    rig.press(0);
    CHECK(rig.lit(0));
    rig.engine.set_setting(SET_LED_SOURCE, LED_FROM_MIDI);
    CHECK(!rig.lit(0));
}

static void test_light_power_budget() {
    Rig rig;
    rig.engine.set_setting(SET_LED_BRIGHTNESS, 31);
    for (uint8_t i = 0; i < CONTROL_COUNT; i++) {
        ControlConfig c = rig.engine.config().controls[i];
        c.r = c.g = c.b = 127;
        rig.engine.set_control(i, c);
        rig.engine.midi_in(0x90, c.note, 127);
    }
    const LightFrame frame = rig.engine.render();
    double milliamps = 0;
    for (const Rgb &c : frame.lights) milliamps += (c.r + c.g + c.b) / 255.0 * 12 * 4 * frame.brightness / 31;
    CHECK(milliamps > 300 && milliamps <= 350);
}

static void test_sysex() {
    Rig rig;
    CHECK((rig.sysex({1}) == Bytes{
        0x41, 1, CONTROL_COUNT, SETTING_COUNT, LIGHT_COUNT,
        FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH,
    }));
    CHECK((rig.sysex({3, SET_BEND_STEP, 0, 64}) == Bytes{0x43, SET_BEND_STEP, 0, 64}));
    CHECK(rig.engine.config().settings[SET_BEND_STEP] == 8192);
    CHECK((rig.sysex({3, SET_VELOCITY, 0, 0}) == Bytes{0x7f, 3}));
    CHECK((rig.sysex({5, 37, 2, 60, 31, 1, 2, 3}) == Bytes{0x45, 37, 2, 60, 31, 1, 2, 3}));
    CHECK((rig.sysex({4, 37}) == Bytes{0x44, 37, 2, 60, 31, 1, 2, 3}));
    CHECK((rig.sysex({5, 37, 2, 60, 40, 1, 2, 3}) == Bytes{0x7f, 5}));
    CHECK((rig.sysex({4, CONTROL_COUNT}) == Bytes{0x7f, 4}));
    CHECK((rig.sysex({2}) == Bytes{0x7f, 2}));
    CHECK((rig.sysex({8}) == Bytes{0x7f, 8}));
    CHECK((rig.sysex({9, 31}) == Bytes{0x49, 31}));
    CHECK(rig.engine.render().lights[31].r > 0);
    CHECK((rig.sysex({7}) == Bytes{0x47}));
    CHECK(rig.engine.config().controls[37].note == 73);

    const uint8_t foreign[] = {0xf0, 0x7e, 0x7f, 6, 1, 0xf7};
    CHECK(handle_sysex(rig.engine, foreign, sizeof(foreign)).length == 0);

    // Whatever we packetise must reassemble to the same bytes.
    for (Bytes body : {Bytes{1}, Bytes{7}, Bytes{4, 0}, Bytes{9, 1}}) {
        Bytes message = {0xf0, 0x7d, 'P', 'M'};
        message.insert(message.end(), body.begin(), body.end());
        message.push_back(0xf7);
        const SysexReply reply = handle_sysex(rig.engine, message.data(), static_cast<uint8_t>(message.size()));
        SysexReceiver receiver;
        uint8_t offset = 0;
        bool complete = false;
        while (offset < reply.length) {
            uint8_t packet[4];
            next_sysex_packet(reply, offset, packet);
            complete = receiver.feed(packet);
        }
        CHECK(complete);
        CHECK(Bytes(receiver.data(), receiver.data() + receiver.length()) == Bytes(reply.data, reply.data + reply.length));
    }

    SysexReceiver receiver;
    const uint8_t start[] = {4, 0xf0, 1, 2}, middle[] = {4, 3, 4, 5}, end[] = {5, 0xf7, 0, 0};
    receiver.feed(start);
    for (int i = 0; i < 100; i++) receiver.feed(middle);
    CHECK(!receiver.feed(end));  // Too long: discarded, not truncated.
}

static void test_led_gamma_monotonic() {
    Rig rig;
    uint8_t prev = 0;
    for (uint8_t vel : {1, 32, 64, 96, 127}) {
        rig.engine.midi_in(0x90, 36, vel);
        const uint8_t b = rig.engine.render().lights[13].b;
        CHECK(b > prev);
        prev = b;
    }
}

int main() {
    test_defaults();
    test_every_control_plays();
    test_full_usb_buffer_never_strands_a_note();
    test_pitch_bend();
    test_other_modes();
    test_push_as_note();
    test_lights();
    test_light_power_budget();
    test_led_gamma_monotonic();
    test_sysex();
    if (failures == 0) puts("All tests passed");
    return failures != 0;
}
