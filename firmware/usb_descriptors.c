// Based on the TinyUSB examples, Copyright (c) 2019 Ha Thach (tinyusb.org),
// MIT licence.

#include <string.h>

#include "pico/unique_id.h"
#include "tusb.h"
#include "version.h"

enum {
  ITF_MIDI,
  ITF_MIDI_STREAMING,
  ITF_NUM_TOTAL
};

#define EPNUM_MIDI_OUT    0x01
#define EPNUM_MIDI_IN     0x81
#define CONFIG_TOTAL_LEN  (TUD_CONFIG_DESC_LEN + TUD_MIDI_DESC_LEN)

// The board keeps Pimoroni's USB IDs. Hosts cache drivers per ID and serial
// number, so the serial carries a suffix to stop a computer that has already
// seen the gamepad firmware from treating this as the same device.
#define SERIAL_SUFFIX     "-MIDI"
static char usb_serial[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + sizeof(SERIAL_SUFFIX)];

void usb_serial_init(void) {
  pico_get_unique_board_id_string(usb_serial, PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 1);
  strcat(usb_serial, SERIAL_SUFFIX);
}

static tusb_desc_device_t const desc_device = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = 0x2e8a,
    .idProduct          = 0x1098,
    .bcdDevice          = FW_BCD_DEVICE,
    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,
    .bNumConfigurations = 0x01
};

uint8_t const *tud_descriptor_device_cb(void) {
  return (uint8_t const *) &desc_device;
}

static uint8_t const desc_configuration[] = {
  // Config number, interface count, string index, total length, attributes, mA.
  // 500 mA covers the button lights; see LED_BUDGET_MA in engine.cpp.
  TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0, 500),
  TUD_MIDI_DESCRIPTOR(ITF_MIDI, 0, EPNUM_MIDI_OUT, EPNUM_MIDI_IN, 64),
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index) {
  (void) index;
  return desc_configuration;
}

static char const *const strings[] = {
  NULL,               // 0: language, handled below
  "Pimoroni",         // 1: manufacturer
  "Picade Max MIDI",  // 2: product
  usb_serial,         // 3: serial
};

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
  (void) langid;
  static uint16_t descriptor[32];
  uint8_t count = 0;

  if (index == 0) {
    descriptor[1] = 0x0409;  // English
    count = 1;
  } else {
    if (index >= TU_ARRAY_SIZE(strings)) return NULL;
    for (char const *c = strings[index]; *c && count < 31; c++) descriptor[1 + count++] = *c;
  }

  descriptor[0] = (uint16_t) ((TUSB_DESC_STRING << 8) | (2 * count + 2));
  return descriptor;
}
