# Picade Max MIDI — SysEx Protocol Specification (v1)

> **Transport:** Class-compliant USB-MIDI (Cable 0)  
> **Frame Format:** `F0 7D 50 4D <CMD> [DATA...] F7`  
> **Max Message Length:** 16 bytes (including `F0` and `F7`)

> [!IMPORTANT]
> **Commercial Release Note:** Manufacturer ID `0x7D` is reserved by the MIDI Association for non-commercial/educational development. Before commercial launch, register an official MIDI Manufacturer ID and bump `PROTOCOL_VERSION` if the header changes.

---

## 1. Framing & Flow Control

![SysEx Protocol Wire Format](diagrams/sysex-protocol.svg)

- **Header:** `F0 7D 50 4D` (`50 4D` = ASCII `"PM"`). Messages with any other header are silently ignored.
- **Request / Response:** Send one command at a time and wait for its reply before sending the next. The firmware holds a single reply buffer and suppresses channel messages while a SysEx reply is being transmitted.
- **Success Reply:** Command byte with bit 6 set (`CMD | 0x40`).
- **Error Reply:** `F0 7D 50 4D 7F <CMD> F7` (invalid argument count, out-of-range ID/value, or flash write failure).
- **14-Bit Integer Encoding:** Values > 127 are transmitted as two 7-bit bytes, little-endian:
  ```text
  lo = value & 0x7F
  hi = (value >> 7) & 0x7F
  value = lo | (hi << 7)
  ```
- **Windows Port-Open Quirk:** Windows MIDI drivers occasionally drop the very first SysEx message sent after opening a port. Clients should retry `CMD_INFO` (`0x01`) once on timeout (1000 ms recommended timeout).

---

## 2. Commands

| Hex | Name | Request Data | Success Reply (`CMD \| 0x40`) | Notes |
|---|---|---|---|---|
| `01` | `INFO` | *(none)* | `41 <ver> <controls> <settings> <lights>` | Returns `1, 38, 17, 32` |
| `02` | `GET_SETTING` | `<id>` | `42 <id> <lo> <hi>` | `id`: `0..16` |
| `03` | `SET_SETTING` | `<id> <lo> <hi>` | `43 <id> <lo> <hi>` | Applies immediately in RAM |
| `04` | `GET_CONTROL` | `<id>` | `44 <id> <ch> <note> <light> <r> <g> <b>` | `id`: `0..37` |
| `05` | `SET_CONTROL` | `<id> <ch> <note> <light> <r> <g> <b>` | `45 <id> <ch> <note> <light> <r> <g> <b>` | Applies immediately in RAM |
| `06` | `SAVE` | *(none)* | `46` | Persists RAM config to RP2040 flash (~50 ms) |
| `07` | `DEFAULTS` | *(none)* | `47` | Loads factory defaults into RAM (call `SAVE` to persist) |
| `08` | `BOOTLOADER` | `42 4F 4F 54` | `48` | Reboots into `RPI-RP2` UF2 bootloader after 50 ms flush |
| `09` | `LOCATE_LIGHT` | `<light>` | `49 <light>` | Lights chain index `0..31` solid white for 3 seconds |

### Control Field Ranges (`GET_CONTROL` / `SET_CONTROL`)

| Field | Range | Meaning |
|---|---|---|
| `id` | `0..37` | `0..18` = Player 1, `19..37` = Player 2 (see §4) |
| `ch` | `0..15` | MIDI Channel 1–16 (0-indexed) |
| `note` | `0..127` | MIDI Note number |
| `light` | `0..31`, `0x7F` | Plasma chain index (0-indexed), or `0x7F` (`127`) = None |
| `r`, `g`, `b` | `0..127` | 7-bit RGB colour (scaled ×2 in firmware to 8-bit) |

---

## 3. Setting IDs (`GET_SETTING` / `SET_SETTING`)

Setting IDs are **append-only** for backwards compatibility (`firmware/config.hpp`).

| ID | Name | Range | Default | Description |
|---|---|---|---|---|
| `0` | `SET_LED_SOURCE` | `0..3` | `3` | Bitmask: `0` = Off, `1` = MIDI In, `2` = Buttons, `3` = Both |
| `1` | `SET_LED_BRIGHTNESS` | `0..31` | `10` | APA102 global brightness |
| `2` | `SET_LED_VELOCITY` | `0..1` | `1` | `1` = MIDI velocity scales LED brightness |
| `3` | `SET_LED_OMNI` | `0..1` | `1` | `1` = Lights respond to any MIDI channel; `0` = own channel only |
| `4` | `SET_LED_IDLE` | `0..127` | `0` | Idle glow level for inactive lights |
| `5` | `SET_VELOCITY` | `1..127` | `100` | Default Note-On velocity |
| `6` | `SET_ENCODER_MODE` | `0..3` | `0` | `0` = Pitch Bend, `1` = Velocity, `2` = CC, `3` = Transpose |
| `7` | `SET_ENCODER_CHANNEL` | `0..15` | `0` | MIDI channel for Pitch Bend, CC, and Push Note |
| `8` | `SET_BEND_STEP` | `1..8192` | `1024` | Pitch bend increment per detent (1024 = 1/8 of full range) |
| `9` | `SET_BEND_RETURN_MS` | `0..10000` | `400` | Auto-centre delay in ms (`0` = stay put until long-press) |
| `10` | `SET_CC_NUMBER` | `0..119` | `1` | MIDI CC number (default `1` = Modulation) |
| `11` | `SET_CC_STEP` | `1..64` | `4` | CC increment per detent |
| `12` | `SET_VELOCITY_STEP` | `1..64` | `4` | Velocity increment per detent |
| `13` | `SET_PUSH_ACTION` | `0..1` | `0` | `0` = Cycle dial mode, `1` = Play Note |
| `14` | `SET_PUSH_NOTE` | `0..127` | `35` | MIDI note played when `SET_PUSH_ACTION = 1` |
| `15` | `SET_ENCODER_REVERSE` | `0..1` | `0` | `1` = Swap CW / CCW direction |
| `16` | `SET_MODE_FLASH` | `0..1` | `1` | `1` = Flash Plasma lights for 200 ms on mode change |

---

## 4. Control Index Map

| Offset | Control | Player 1 ID | Default P1 Note | Player 2 ID | Default P2 Note |
|---|---|---|---|---|---|
| 0 | A | `0` | `36` (C2) | `19` | `55` (G3) |
| 1 | B | `1` | `37` (C♯2) | `20` | `56` (G♯3) |
| 2 | X | `2` | `38` (D2) | `21` | `57` (A3) |
| 3 | Y | `3` | `39` (D♯2) | `22` | `58` (A♯3) |
| 4 | Start | `4` | `40` (E2) | `23` | `59` (B3) |
| 5 | Select | `5` | `41` (F2) | `24` | `60` (C4) |
| 6 | L1 | `6` | `42` (F♯2) | `25` | `61` (C♯4) |
| 7 | R1 | `7` | `43` (G2) | `26` | `62` (D4) |
| 8 | L2 | `8` | `44` (G♯2) | `27` | `63` (D♯4) |
| 9 | R2 | `9` | `45` (A2) | `28` | `64` (E4) |
| 10 | L3 | `10` | `46` (A♯2) | `29` | `65` (F4) |
| 11 | R3 | `11` | `47` (B2) | `30` | `66` (F♯4) |
| 12 | Hotkey | `12` | `48` (C3) | `31` | `67` (G4) |
| 13 | X1 | `13` | `49` (C♯3) | `32` | `68` (G♯4) |
| 14 | X2 | `14` | `50` (D3) | `33` | `69` (A4) |
| 15 | Up | `15` | `51` (D♯3) | `34` | `70` (A♯4) |
| 16 | Down | `16` | `52` (E3) | `35` | `71` (B4) |
| 17 | Left | `17` | `53` (F3) | `36` | `72` (C5) |
| 18 | Right | `18` | `54` (F♯3) | `37` | `73` (C♯5) |

---

## 5. Example Exchanges

**Query board info:**
```text
Host → Board:  F0 7D 50 4D 01 F7
Board → Host:  F0 7D 50 4D 41 01 26 11 20 F7
               (ver=1, controls=38, settings=17, lights=32)
```

**Set Pitch Bend step to 1024 (`lo = 0x00, hi = 0x08`):**
```text
Host → Board:  F0 7D 50 4D 03 08 00 08 F7
Board → Host:  F0 7D 50 4D 43 08 00 08 F7
```

**Save configuration to flash:**
```text
Host → Board:  F0 7D 50 4D 06 F7
Board → Host:  F0 7D 50 4D 46 F7
```
