#pragma once

// CFG_TUSB_MCU and CFG_TUSB_OS are supplied by the Pico SDK.

#ifndef BOARD_TUD_RHPORT
#define BOARD_TUD_RHPORT          0
#endif

#define CFG_TUD_ENABLED           1
#define CFG_TUD_ENDPOINT0_SIZE    64

#define CFG_TUD_HID               0
#define CFG_TUD_CDC               0
#define CFG_TUD_MSC               0
#define CFG_TUD_MIDI              1
#define CFG_TUD_VENDOR            0

#define CFG_TUD_MIDI_RX_BUFSIZE   512
#define CFG_TUD_MIDI_TX_BUFSIZE   256
