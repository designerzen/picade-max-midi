# Picade Max MIDI — Product Readiness Review & Upgrade Roadmap

> **Audit Scope:** Full review of firmware (`firmware/`), unit tests (`tests/`), web platform (`site/`), CI/CD (`.github/workflows/build.yml`), and documentation (`README.md`) as of commit `73099d5`.
> **Goal:** Elevate `picade-max-midi` from a working hardware prototype to a commercial-grade, official product.

---

## Executive Summary

The engineering foundation is **remarkably clean, lean, and well-structured**. Separating hardware-independent MIDI/LED/SysEx logic (`engine.cpp`, `config.cpp`, `sysex.cpp`) from RP2040 peripherals (`picade.cpp`, `plasma.cpp`, `storage.cpp`) allows 100% deterministic PC unit testing, and the zero-build-step Web MIDI site is fast and approachable.

However, shipping this as an **official product** introduces requirements around **USB/MIDI legal compliance, power-loss resilience, first-5-minute unboxing UX, musical versatility, release engineering, and visual/documentation polish**.

### Overall Scorecard

| Area | Current State | Launch Readiness | Top Priority |
|---|---|---|---|
| **Firmware Core** | Clean, tested, low-latency | 8 / 10 | Atomic flash saves, gamma curve, press debounce, FW version in SysEx |
| **USB / MIDI Compliance** | Prototype IDs (`0x7D`, shared PID) | 4 / 10 | Official VID/PID strategy, commercial SysEx Manufacturer ID, `bcdDevice` |
| **Web Configurator & Tester** | Functional, minimal | 6.5 / 10 | Export/import presets, bulk templates, unsaved guard, design system |
| **Hardware Wiring & Safety** | Dial SVG only | 6 / 10 | Full board/button/Plasma diagrams, QSG, `3V3` physical safety callout |
| **Documentation & Release** | Good README, rolling `main` deploy | 5.5 / 10 | Versioned GitHub Releases, CHANGELOG, SysEx spec, DAW guides |

---

## Prioritized Upgrade Roadmap

### P0 — Launch Blockers (Must Complete Before Official Release)

1. **USB & MIDI Identity Compliance (`firmware/usb_descriptors.c`, `firmware/sysex.cpp`)**
   - **USB VID/PID:** Currently reuses Pimoroni's `0x2e8a:0x1098` with a `-MIDI` serial suffix and `"Pimoroni"` manufacturer string. Confirm with Pimoroni whether `0x1098` is approved for official dual-firmware shipping or if a dedicated PID should be allocated from Raspberry Pi's VID pool.
   - **SysEx Manufacturer ID:** Currently uses `0x7D`, which the MIDI Association reserves strictly for *non-commercial / educational* use. Register and adopt an official commercial SysEx Manufacturer ID (1-byte or 3-byte) before v1.0 ships, as changing it later breaks third-party tools.
   - **Firmware Version Reporting:** Extend `CMD_INFO` (or add `CMD_VERSION`) to return `major, minor, patch` and update `bcdDevice` in `usb_descriptors.c` from `CMakeLists.txt` (`PROJECT_VERSION`). This enables the web configurator to show *"Update available: v1.2.0"* automatically.

2. **Power-Loss-Safe Flash Storage (`firmware/storage.cpp`)**
   - Currently erases and rewrites a single 4 KB sector (`PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE`). If USB power drops during the ~45 ms erase window, the user's custom light-matching and note map are wiped back to defaults.
   - **Fix:** Implement A/B ping-pong storage across the last two 4 KB sectors with a monotonic `uint32_t sequence` counter. Always write to the older sector; on boot, load the valid sector with the highest sequence number.

3. **Button Glitch Immunity (`firmware/picade.cpp`)**
   - `picade_read_buttons()` currently uses a 5 ms OR-history: presses trigger on the *first* 1 ms sample. While latency is 0 ms, a single 1 ms EMI spike or loose-wire brush triggers a 5 ms phantom note burst (observed directly during hardware testing).
   - **Fix:** Require 2 consecutive 1 ms scans (2 ms) to confirm a press, and 5 ms to confirm release. 2 ms is well below human rhythmic perception (~10 ms) and eliminates phantom bursts.

4. **Semantic Releases & Production Copy (`.github/workflows/build.yml`, `site/index.html`)**
   - Remove *"This is an early version."* from `site/index.html`.
   - Trigger formal GitHub Releases on `v*.*.*` tags, attaching `picade-max-midi-vX.Y.Z.uf2`, SHA-256 checksums, and release notes from `CHANGELOG.md`.
   - Keep `main` deploying a `latest` or `stable` channel separately from `beta` builds.

5. **Web Configurator Safety & Reliability (`site/configure/index.html`, `site/assets/picade-midi.js`)**
   - **Unsaved changes guard:** Track dirty state, highlight **Save to board** as the primary CTA when unsaved edits exist, and attach a `beforeunload` confirmation dialog.
   - **SysEx retry hardening:** Extend the single-retry mechanism beyond `info()` to all idempotent read/write SysEx commands so transient Windows MIDI hiccups never abort a 55-command config load.
   - **Non-Web-MIDI browser UX:** Detect missing `navigator.requestMIDIAccess` on page load (Safari, iOS) and display an informative banner up front rather than failing after clicking Connect.

---

### P1 — Product Polish (High Impact for Customer Experience)

1. **Perceptually Linear LED Gamma Correction (`firmware/engine.cpp`)**
   - Velocity-to-brightness currently scales linearly (`24 + level * 103 / 127`). Human eyes perceive brightness logarithmically, making soft and loud notes look nearly identical.
   - **Fix:** Apply a 128-entry gamma lookup table (γ = 2.2) before the 350 mA power budget scaler.

2. **Configuration Backup, Sharing & One-Click Templates (`site/configure/index.html`)**
   - **Export / Import JSON** (`.picademidi.json`): Let users save cabinet layouts, share presets, or restore after a factory reset.
   - **Quick-Fill Templates** (zero firmware changes required):
     - *GM Drum Rack* (Ch 1, C1–C♯4)
     - *C Minor Pentatonic* (No wrong notes)
     - *Chromatic Split Duet* (P1 Ch 1, P2 Ch 2)
     - *Player 1 Cyan / Player 2 Magenta* or *Rainbow* colour themes

3. **Live Runtime Telemetry & Improved Tester (`site/test/index.html`)**
   - Add a sound preset selector to the built-in Web Audio synth: **Drum Kit** (synthesized kick/snare/hat/tom mapped to notes 36–54), **Warm Synth**, and **Electric Keys** — dramatically improving the first-5-minute unboxing experience.
   - Warn the user if **Run light test** is clicked while `Lights respond to` does not include `MIDI in`.
   - Expose current runtime dial mode, velocity, and transpose offset via a lightweight SysEx query (`CMD_STATE`) so the Test and Configure pages reflect live hardware state.

4. **Bulk SysEx Transfer (`firmware/sysex.hpp`, `firmware/sysex.cpp`)**
   - Loading config currently takes 55 sequential round-trips (17 settings + 38 controls). Adding a `CMD_BULK_DUMP` or increasing `SysexReply` capacity cuts connect time from ~400 ms to <50 ms.

5. **Apply the Official Design System (`docs/DESIGN_SYSTEM.md`, `site/assets/tokens.css`)**
   - Upgrade `site/` to use the unified token architecture, hero layout, status badges, callout cards for electrical safety, responsive tables, and proper favicon / OpenGraph meta tags.

---

### P2 — Pro Musical Features (v1.1+ Differentiation)

1. **Per-Control Message Types (`Note`, `CC Momentary`, `CC Toggle`, `Program Change`)**
   - Turns arcade buttons into DAW transport controls (Play/Stop/Record), mute/solo toggles, or scene launchers alongside musical notes.
2. **Multiple On-Board Preset Banks (4 Banks)**
   - Switchable via Hotkey + P1 A/B/X/Y or via SysEx. Store all 4 banks inside a single 4 KB flash sector (~1.1 KB total).
3. **Joystick Modes**
   - Allow P1/P2 joysticks to act as 4-way notes (default), **Pitch Bend / Modulation** (Up/Down = Mod, Left/Right = Bend), or **Octave / Bank Switchers**.
4. **MIDI Clock & Beat-Sync Lighting**
   - Listen to MIDI Clock (`0xF8`) and Start/Stop (`0xFA`/`0xFC`) to gently pulse idle lights in time with the DAW's BPM.
5. **Velocity Curves & Per-Note Polyphony / Latch Mode**
   - Optional Latch (toggle note on/off per press) for drone pads and loop triggers.

---

## Documentation Improvements

To support customers from unboxing to studio integration, expand the documentation suite into clear, task-oriented guides:

| Document | Audience | Purpose | Status |
|---|---|---|---|
| `README.md` | Developers & Makers | Concise overview, build/test instructions, links to full docs | Exists — refine links |
| `docs/DESIGN_SYSTEM.md` | Design & Web Team | Brand palette, typography, tokens, component & SVG standards | **Created** |
| `docs/SYSEX_PROTOCOL.md` | Integrators & DAW Scripters | Complete byte-level SysEx spec, setting IDs, examples | **Created** |
| `docs/diagrams/*.svg` | Customers & Docs | Architecture, full wiring, dial state machine, SysEx framing | **Created (4 SVGs)** |
| `docs/QUICK_START.md` | End Users (Box Insert) | Printable 1-page setup card with safety warnings & QR code | Recommended next |
| `docs/DAW_GUIDES.md` | Musicians | Step-by-step screenshots for Ableton Live, Logic Pro, FL Studio, GarageBand, Bitwig | Recommended next |
| `CHANGELOG.md` | All Users | Keep-a-Changelog format tied to GitHub Releases | Recommended next |
| `CONTRIBUTING.md` | Open Source Contributors | Code style, PC test workflow, hardware-in-the-loop verification | Recommended next |

---

## Verification & Quality Assurance Checklist for v1.0

- [ ] **Hardware-in-the-loop (HIL) sign-off:** All 38 controls (P1 + P2 buttons & joysticks), all 32 Plasma positions, rotary CW/CCW + short/long press verified on physical board.
- [ ] **Power budget test:** Measure actual USB current draw with a USB power meter at 100% white across 30 Plasma buttons (verify ≤ 450 mA total including RP2040).
- [ ] **Cross-OS Web MIDI matrix:** Verify Connect, Save, Light Matching, and Bootloader entry on Windows 11 (Chrome/Edge), macOS (Chrome/Firefox), and Linux (Chrome/Firefox + udev rules if needed).
- [ ] **Flash power-loss test:** Unplug USB during repeated saves and confirm zero corruption (once A/B ping-pong is implemented).
- [ ] **Accessibility audit:** Verify WCAG AA contrast on both light and dark themes, keyboard navigation across all configurator controls, and screen-reader labels.
