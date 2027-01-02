# Changelog

All notable changes to **Picade Max MIDI** are documented in this file.  
Format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2027-01-02

### Added
- **Power-loss-safe flash storage:** A/B ping-pong persistence across the last two 4 KB flash sectors with monotonic sequence numbering and FNV-1a checksums (`firmware/storage.cpp`).
- **Firmware version reporting:** Shared `firmware/version.h` powering USB `bcdDevice` and SysEx `CMD_INFO` (`major, minor, patch`), displayed as a badge in the Web Configurator and Tester.
- **Perceptually linear LED gamma curve:** Smooth velocity-to-brightness mapping while preserving the 350 mA USB current limiter (`firmware/engine.cpp`).
- **Asymmetric matrix debounce:** 2 ms press confirmation eliminates 1 ms EMI/wire-handling glitches while keeping musical latency under 2 ms (`firmware/picade.cpp`).
- **Design System & Diagrams:** Formal design system (`docs/DESIGN_SYSTEM.md`), CSS tokens (`site/assets/tokens.css`), and 4 technical/wiring SVG diagrams (`docs/diagrams/`).
- **Web Configurator upgrades:** Unsaved-changes guard (`beforeunload` + primary Save highlight), JSON configuration Export/Import, one-click musical templates (*GM Drum Rack*, *C Minor Pentatonic*, *2-Player Split Duet*, *Reset Colours*), upfront browser compatibility notice, and SysEx retry resilience.
- **Web Tester upgrades:** Built-in **Drum Kit**, **Warm Synth**, and **Arcade Lead** Web Audio presets, plus a MIDI-in lighting warning when running the light test.
- **Launch documentation:** `docs/PRODUCT_REVIEW.md`, `docs/SYSEX_PROTOCOL.md`, `docs/QUICK_START.md`, `docs/DAW_GUIDES.md`, and tagged GitHub Release automation.

### Fixed
- Corrected rotary encoder GPIO pin mapping (`ADC2` = GPIO 29, `ADC1` = GPIO 28, `ADC0` = GPIO 27) and updated wiring diagrams.
- Added automatic SysEx retry for Windows first-packet drops after opening a MIDI port.
