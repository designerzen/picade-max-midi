# Picade Max MIDI

Firmware that turns Pimoroni's Picade Max USB board into a MIDI controller.
Every button and joystick direction plays a note, the Plasma button lights
respond to MIDI, and a rotary encoder on the ADC header adds pitch bend,
velocity, control change or transpose.

**Start here: <https://designerzen.github.io/picade-max-midi/>** has the
firmware download, a step-by-step guide, a tester that makes sound, and the
configurator.

### Documentation

- [Quick Start Guide](docs/QUICK_START.md) — 1-page setup, safety, and wiring summary
- [DAW Setup Guides](docs/DAW_GUIDES.md) — Ableton Live, Logic Pro, FL Studio, Bitwig Studio
- [SysEx Protocol Specification](docs/SYSEX_PROTOCOL.md) — Complete wire format, commands, and setting IDs
- [Design System](docs/DESIGN_SYSTEM.md) — Visual language, colour tokens, and diagram standards
- [Product Readiness Review](docs/PRODUCT_REVIEW.md) — Architecture audit and roadmap
- [Changelog](CHANGELOG.md) — Versioned release history

It replaces the gamepad firmware: the board appears as a class-compliant USB
MIDI device called **Picade Max MIDI**, with no gamepad or serial port. The
matrix scan, encoder decoding and light order come from
[picade-max-input-utils](https://github.com/designerzen/picade-max-input-utils),
which is based on Pimoroni's
[picade-max-input](https://github.com/pimoroni/picade-max-input).

## Install

1. Hold `RESET` and press `BOOT`, then release both. A drive called `RPI-RP2`
   appears.
2. Copy `picade-max-midi.uf2` to it. The board restarts by itself.

To go back, do the same with Pimoroni's UF2.

## Buttons

All notes start on channel 1 at velocity 100, numbered in this order:

| | A | B | X | Y | Start | Select | L1 | R1 | L2 | R2 | L3 | R3 | Hotkey | X1 | X2 | Up | Down | Left | Right |
|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|
| **Player 1** | 36 | 37 | 38 | 39 | 40 | 41 | 42 | 43 | 44 | 45 | 46 | 47 | 48 | 49 | 50 | 51 | 52 | 53 | 54 |
| **Player 2** | 55 | 56 | 57 | 58 | 59 | 60 | 61 | 62 | 63 | 64 | 65 | 66 | 67 | 68 | 69 | 70 | 71 | 72 | 73 |

The names are the ones the gamepad firmware uses, which do not all match the
labels on the PCB. The configurator highlights whichever button you press.

## Lights

A button lights while the host holds its note, on any channel, and while you
press it. Velocity sets the brightness. You can choose either source alone,
follow only the button's own channel, or give unlit buttons an idle glow.

Total light output is limited to about 350 mA to stay within what a USB port
supplies, so many bright buttons at once will dim together.

## Dial

Unplug USB, then wire a passive rotary encoder to the header beside the USB
socket, labelled `⊖, ADC2, ADC1, ADC0, 3V3`:

![Dial wiring: black to ground, red to ADC2, yellow to ADC1, blue to ADC0, and 3V3 empty](site/assets/dial-wiring.svg)

| Encoder | Header | Wire in the diagram |
|-|-|-|
| Common | `⊖` (ground) | Black |
| Push switch | `ADC2` (GPIO 29) | Red |
| A | `ADC1` (GPIO 28) | Yellow |
| B | `ADC0` (GPIO 27) | Blue |

Leave `3V3` empty: a wire there can short the board's power to ground. The
colours are for Pimoroni's Picade Max Encoder on a 4-pin JST-SH cable with
black, red, blue and yellow wires. Other cables and encoders may differ.

The GPIO numbers were measured on a board. The header's labels are one lower
than the RP2040's own ADC channel numbers.

Press the dial to move to the next mode. The buttons flash and the board's LED
changes to the mode's colour. Hold the dial for 0.6 seconds to reset the
current mode's value.

| Mode | Colour | Turning the dial |
|-|-|-|
| Pitch bend | Blue | Bends by 1/8 of the range per click, then recentres 0.4 s after the last click |
| Velocity | Green | Changes the velocity of the notes that follow |
| Control change | Purple | Sends CC 1 (modulation) |
| Transpose | Orange | Shifts every button by a semitone per click |

The push switch can play a note instead; the mode is then set in the
configurator.

## Configure

Open the [configurator](https://designerzen.github.io/picade-max-midi/configure/)
in a browser with Web MIDI, such as Chrome, Edge or Firefox, and choose
**Connect**. Changes take effect at once and are kept after **Save to board**.

Lights are numbered in the order they are chained together. If yours are wired
differently from the defaults, use **Start matching** to pair each light with
its button.

On Windows, close other MIDI software first if the page cannot open the port.

### SysEx protocol

Messages are `F0 7D 50 4D <command> <data> F7`. A reply carries the command
plus `40`; an error is `7F <command>`. Numbers are hexadecimal, and `lo hi` is a
14-bit value, low seven bits first. Wait for each reply before sending the next
request.

| Command | Data | Reply data |
|-|-|-|
| `01` Information | | protocol version, controls, settings, lights |
| `02` Read setting | id | id, lo, hi |
| `03` Write setting | id, lo, hi | id, lo, hi |
| `04` Read control | id | id, channel, note, light, r, g, b |
| `05` Write control | id, channel, note, light, r, g, b | the same |
| `06` Save to flash | | |
| `07` Load defaults | | |
| `08` Enter bootloader | `42 4F 4F 54` | |
| `09` Find light | light | light |

Channels and lights count from 0, light `7F` means none, and colours run from
0 to `7F`. Setting IDs and ranges are in `firmware/config.hpp`.

## Build

This needs CMake, `arm-none-eabi-gcc` and
[pico-sdk](https://github.com/raspberrypi/pico-sdk) 2.3.0 with its TinyUSB
submodule.

```sh
cmake -S firmware -B build/firmware -DCMAKE_BUILD_TYPE=Release -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build/firmware
```

The MIDI, light and SysEx logic does not depend on the hardware and is tested
on the PC:

```sh
cmake -S tests -B build/tests
cmake --build build/tests
ctest --test-dir build/tests -C Debug --output-on-failure
```

## Website

`site/` is plain HTML and JavaScript with no build step. To work on it:

```sh
python -m http.server 8000 -d site
```

The **Build** workflow tests and builds the firmware. On `main` it then
publishes the site, with that UF2 in `site/firmware/`. In the repository's
**Settings > Pages**, the source has to be **GitHub Actions**.
