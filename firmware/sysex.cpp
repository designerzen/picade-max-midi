#include "sysex.hpp"
#include "version.h"

#include <cstring>
#include <initializer_list>

namespace {
// Note: 0x7D is the MIDI Association non-commercial/dev ID. Replace with a
// registered commercial Manufacturer ID before mass-market release.
constexpr uint8_t HEADER[] = {0xf0, 0x7d, 'P', 'M'};
constexpr uint8_t PROTOCOL_VERSION = 1;
constexpr uint8_t REPLY = 0x40;
constexpr uint8_t ERROR_REPLY = 0x7f;

enum Command : uint8_t {
    CMD_INFO = 1,
    CMD_GET_SETTING,
    CMD_SET_SETTING,
    CMD_GET_CONTROL,
    CMD_SET_CONTROL,
    CMD_SAVE,
    CMD_DEFAULTS,
    CMD_BOOTLOADER,
    CMD_LOCATE_LIGHT,
};

SysexReply make_reply(std::initializer_list<uint8_t> body, SysexAction action = SysexAction::NONE) {
    SysexReply reply = {};
    memcpy(reply.data, HEADER, sizeof(HEADER));
    reply.length = sizeof(HEADER);
    for (uint8_t byte : body) reply.data[reply.length++] = byte;
    reply.data[reply.length++] = 0xf7;
    reply.action = action;
    return reply;
}
} // namespace

bool SysexReceiver::feed(const uint8_t packet[4]) {
    uint8_t count;
    switch (packet[0] & 0x0f) {
        case 0x4: case 0x7: count = 3; break;
        case 0x6: count = 2; break;
        case 0x5: count = 1; break;
        default: return false;
    }
    for (uint8_t i = 1; i <= count; i++) {
        const uint8_t byte = packet[i];
        if (byte == 0xf0) {
            active_ = true;
            overflow_ = false;
            length_ = 0;
        }
        if (!active_) continue;
        if (length_ < sizeof(buffer_)) buffer_[length_++] = byte;
        else overflow_ = true;
        if (byte == 0xf7) {
            active_ = false;
            return !overflow_;
        }
    }
    return false;
}

SysexReply handle_sysex(Engine &engine, const uint8_t *message, uint8_t length) {
    // Not addressed to us: stay silent.
    if (length < sizeof(HEADER) + 2 || memcmp(message, HEADER, sizeof(HEADER)) != 0) return {};

    const uint8_t command = message[4];
    const uint8_t *args = message + 5;
    const uint8_t count = length - 6;
    const uint8_t ok = command | REPLY;
    const SysexReply error = make_reply({ERROR_REPLY, command});

    switch (command) {
        case CMD_INFO:
            return make_reply({
                ok, PROTOCOL_VERSION, CONTROL_COUNT, SETTING_COUNT, LIGHT_COUNT,
                FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH,
            });

        case CMD_GET_SETTING:
        case CMD_SET_SETTING: {
            if (count != (command == CMD_GET_SETTING ? 1 : 3) || args[0] >= SETTING_COUNT) return error;
            if (command == CMD_SET_SETTING
                && !engine.set_setting(args[0], static_cast<uint16_t>(args[1] | (args[2] << 7)))) return error;
            const uint16_t value = engine.config().settings[args[0]];
            return make_reply({ok, args[0], static_cast<uint8_t>(value & 0x7f), static_cast<uint8_t>(value >> 7)});
        }

        case CMD_GET_CONTROL:
        case CMD_SET_CONTROL: {
            if (count != (command == CMD_GET_CONTROL ? 1 : 7) || args[0] >= CONTROL_COUNT) return error;
            if (command == CMD_SET_CONTROL
                && !engine.set_control(args[0], {args[1], args[2], args[3], args[4], args[5], args[6]})) return error;
            const ControlConfig &c = engine.config().controls[args[0]];
            return make_reply({ok, args[0], c.channel, c.note, c.light, c.r, c.g, c.b});
        }

        case CMD_SAVE: {
            SysexReply reply = {};
            reply.action = SysexAction::SAVE;
            return reply;
        }

        case CMD_DEFAULTS:
            engine.set_config(default_config());
            return make_reply({ok});

        case CMD_BOOTLOADER:
            // Spelled out so that a stray message cannot take the board offline.
            if (count != 4 || memcmp(args, "BOOT", 4) != 0) return error;
            return make_reply({ok}, SysexAction::BOOTLOADER);

        case CMD_LOCATE_LIGHT:
            if (count != 1 || args[0] >= LIGHT_COUNT) return error;
            engine.locate_light(args[0]);
            return make_reply({ok, args[0]});

        default:
            return error;
    }
}

SysexReply save_reply(bool ok) {
    if (ok) return make_reply({CMD_SAVE | REPLY});
    return make_reply({ERROR_REPLY, CMD_SAVE});
}

void next_sysex_packet(const SysexReply &reply, uint8_t &offset, uint8_t packet[4]) {
    const uint8_t remaining = reply.length - offset;
    const uint8_t count = remaining < 3 ? remaining : 3;
    memset(packet, 0, 4);
    // 4 = SysEx continues; 5, 6, 7 = ends with one, two or three bytes.
    packet[0] = remaining > 3 ? 0x4 : 0x4 + count;
    memcpy(packet + 1, reply.data + offset, count);
    offset += count;
}
