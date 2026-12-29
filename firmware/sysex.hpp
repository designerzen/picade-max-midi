#pragma once

#include "engine.hpp"

// Configuration over SysEx: F0 7D 50 4D <command> <data...> F7.
// The commands are listed in README.md.

enum class SysexAction : uint8_t { NONE, SAVE, BOOTLOADER };

struct SysexReply {
    uint8_t data[16];
    uint8_t length;      // 0 = nothing to send
    SysexAction action;  // For the caller to carry out
};

// Reassembles SysEx from USB-MIDI event packets.
class SysexReceiver {
public:
    // Returns true when the packet completes a message, F0 and F7 included.
    bool feed(const uint8_t packet[4]);
    const uint8_t *data() const { return buffer_; }
    uint8_t length() const { return length_; }

private:
    uint8_t buffer_[16] = {};
    uint8_t length_ = 0;
    bool active_ = false;
    bool overflow_ = false;
};

SysexReply handle_sysex(Engine &engine, const uint8_t *message, uint8_t length);
// The result of a save is only known once the caller has done it.
SysexReply save_reply(bool ok);

// Splits a complete message into USB-MIDI packets, advancing `offset`.
void next_sysex_packet(const SysexReply &reply, uint8_t &offset, uint8_t packet[4]);
