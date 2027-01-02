# Picade Max MIDI — Quick Start Guide

> **Web App & Downloads:** <https://designerzen.github.io/picade-max-midi/>  
> **Device Name:** `Picade Max MIDI` (Class-compliant USB-MIDI · No drivers required)

---

## 1. Install Firmware (1 Minute)

1. Download **`picade-max-midi.uf2`** from the website.
2. Plug the Picade Max USB Controller into your computer with a **USB-C data cable**.
3. On the board, **hold `RESET`, press `BOOT`, then release both**. A USB drive named **`RPI-RP2`** appears.
4. Drag `picade-max-midi.uf2` onto `RPI-RP2`. The board reboots automatically as **Picade Max MIDI**.

---

## 2. Wire Your Hardware

> [!CAUTION]
> **Always unplug USB-C before connecting or moving any wires.**

![Complete Hardware Wiring Overview](diagrams/button-plasma-wiring.svg)

### Arcade Buttons & Joysticks
- Connect each microswitch's **`COM`** and **`NO`** terminals to a single **2-pin button pair** on the board.
- Do **not** wire button switches to ground—the board uses a 5×8 key matrix.

### Plasma Illuminated Buttons (Optional)
- Connect the board's **Plasma** socket to **`IN`** on the first light, then chain **`OUT` → `IN`** through up to 32 lights in any physical order.
- Pair lights to buttons in **Configure → Start matching**, then click **Save to board**.

### Rotary Dial (Optional)
Wire a passive encoder to the 5-pin header next to USB-C (`⊖, ADC2, ADC1, ADC0, 3V3`):

| Encoder | Board Pin | Pimoroni JST-SH Wire |
|---|---|---|
| Common / Ground | `⊖` | **Black** |
| Push Switch | `ADC2` (GPIO 29) | **Red** |
| Signal A | `ADC1` (GPIO 28) | **Yellow** |
| Signal B | `ADC0` (GPIO 27) | **Blue** |
| **Do NOT connect** | **`3V3`** | **LEAVE EMPTY** |

> [!CAUTION]
> **Never connect any wire to `3V3`**, regardless of wire colour. Connecting it through the encoder shorts the 3.3 V rail to ground.

---

## 3. Dial Modes Cheat Sheet

- **Short press:** Cycle mode (buttons flash the mode colour for 0.2 s)
- **Hold 0.6 s:** Reset current mode's value

| Mode | LED Colour | Turn CW / CCW |
|---|---|---|
| **Pitch Bend** | Blue | Bend ±1/8 range per click (auto-centres after 0.4 s) |
| **Velocity** | Green | Adjust Note-On velocity (1–127) |
| **Control Change** | Purple | Adjust CC 1 Modulation (0–127) |
| **Transpose** | Orange | Shift all notes ±1 semitone (±48 max) |

---

## 4. Test & Customise

1. Open **Test & Play** in Chrome, Edge, or Firefox and click **Connect** to hear your buttons immediately with the built-in drum kit and synth.
2. Open **Configure** to change notes, channels, RGB colours, apply one-click scale/drum templates, or back up your layout to JSON.
3. Click **Save to board** to store settings permanently in flash.
4. **Close browser tabs** before opening your DAW (Windows allows one MIDI client at a time).
