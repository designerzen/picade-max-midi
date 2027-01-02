# Picade Max MIDI — Product Design System

> **Version:** 1.0  
> **Tokens:** [`site/assets/tokens.css`](../site/assets/tokens.css)  
> **Scope:** Web Platform (Guide, Tester, Configurator), Hardware & Technical Diagrams, Printed Quick-Start Guides, and Product Documentation.

---

## 1. Brand & Aesthetic Philosophy

Picade Max MIDI sits at the intersection of **tactile arcade hardware** and **modern studio instruments** (inspired by Teenage Engineering, Pimoroni hardware clarity, and Ableton's functional minimalism).

- **Hardware-First Clarity:** Every UI colour has a physical counterpart on the cabinet — Player 1 Cyan, Player 2 Magenta, and the 4 Dial Mode LED colours match the firmware's exact RGB output.
- **Zero-Friction Utility:** Zero build steps, instant load times, clear hierarchy, and no decorative clutter. Musicians in a dimly lit studio and makers at a workbench both need high legibility.
- **Safety Through Design:** Electrical warnings (such as leaving `3V3` empty on the dial header) use unmistakable high-contrast crimson visual language across docs, web, and SVG diagrams.

---

## 2. Color System

All colours are defined as CSS custom properties in [`site/assets/tokens.css`](../site/assets/tokens.css) using semantic roles that adapt cleanly between **Light Mode** (workbench/daylight) and **Dark Mode** (studio/stage).

### 2.1 Surfaces & Neutrals

| Token | Light Mode | Dark Mode | Usage |
|---|---|---|---|
| `--surface-canvas` | `#F6F7F9` | `#121318` | Page background |
| `--surface-card` | `#FFFFFF` | `#1B1D24` | Elevated panels, tables, controls |
| `--surface-subtle` | `#ECEEF2` | `#242731` | Code blocks, diagram backdrops, recessed wells |
| `--ink-primary` | `#16181D` | `#F0F2F6` | Headings, primary copy |
| `--ink-secondary` | `#4E5361` | `#A2A8B8` | Descriptions, metadata, table headers |
| `--ink-muted` | `#747A8A` | `#707688` | Disabled labels, captions |
| `--border-subtle` | `#D8DCE3` | `#2E323F` | Dividers, card outlines |
| `--border-strong` | `#B7BDC9` | `#454B5E` | Input borders, interactive outlines |

### 2.2 Hardware-Aligned Accent Palette

| Token | Light Mode | Dark Mode | Firmware RGB | Meaning |
|---|---|---|---|---|
| `--accent-p1` | `#0070A8` | `#38BDF8` | `(0, 180, 255)` | Player 1 buttons, Primary CTA, Links |
| `--accent-p2` | `#C42462` | `#FF6B9E` | `(255, 40, 140)` | Player 2 buttons, Step numbers, Highlights |
| `--mode-bend` | `#1D4ED8` | `#3B82F6` | `(0, 60, 255)` | Dial Mode 0: Pitch Bend |
| `--mode-velocity` | `#15803D` | `#22C55E` | `(0, 255, 30)` | Dial Mode 1: Velocity |
| `--mode-cc` | `#7E22CE` | `#C084FC` | `(200, 0, 255)` | Dial Mode 2: Control Change |
| `--mode-transpose` | `#C2410C` | `#FB923C` | `(255, 120, 0)` | Dial Mode 3: Transpose |

### 2.3 Semantic Status Colours

| Token | Light Mode | Dark Mode | Usage |
|---|---|---|---|
| `--status-ok` | `#15803D` | `#4ADE80` | Connected, Saved, Test Passed |
| `--status-warn` | `#B45309` | `#FBBF24` | Unsaved changes, Caution notes |
| `--status-danger` | `#B91C1C` | `#F87171` | Electrical hazard (`3V3` warning), Errors, Disconnected |
| `--status-hit` | `#CCEBF9` | `#13425B` | Live MIDI note-on row highlight |

---

## 3. Typography

Zero external font requests so the configurator works offline and loads instantaneously.

| Role | Font Stack | Size | Weight | Line Height | Tracking |
|---|---|---|---|---|---|
| **Display / H1** | `system-ui, -apple-system, 'Segoe UI', Roboto, sans-serif` | `2.25rem` (36px) | `700` | `1.15` | `-0.02em` |
| **Section / H2** | Sans | `1.4rem` (22.4px) | `700` | `1.25` | `-0.01em` |
| **Subsection / H3** | Sans | `1.05rem` (16.8px) | `600` | `1.35` | `0` |
| **Body** | Sans | `1rem` (16px) | `400` | `1.6` | `0` |
| **UI Control / Label** | Sans | `0.9375rem` (15px) | `500` | `1.4` | `0` |
| **Caption / Meta** | Sans | `0.8125rem` (13px) | `400` | `1.45` | `0` |
| **Monospace / Hex / Pin** | `ui-monospace, 'SFMono-Regular', Consolas, monospace` | `0.875rem` (14px) | `500` | `1.5` | `0` |

- **Measure:** Cap prose paragraphs and list items at `44rem` (~65–75 characters) for comfortable reading.
- **Numeric Alignment:** Use `font-variant-numeric: tabular-nums` on MIDI note numbers, channels, pitch bend readouts, and SysEx logs so live values never jitter horizontally.

---

## 4. Spacing, Layout & Elevation

Built on a **4px base unit** (`0.25rem`):

- `--space-1`: `4px` (tight icon-text gaps)
- `--space-2`: `8px` (control groups, badges)
- `--space-3`: `12px` (card inner gaps, table cells)
- `--space-4`: `16px` (standard padding, form rows)
- `--space-6`: `24px` (card padding, grid gutters)
- `--space-8`: `32px` (subsection spacing)
- `--space-12`: `48px` (major section rhythm)

**Radii:**
- `--radius-sm`: `4px` (badges, `<kbd>`, `<code>`, wire plugs)
- `--radius-md`: `8px` (buttons, inputs, log panels)
- `--radius-lg`: `12px` (cards, callouts, diagram frames)
- `--radius-full`: `9999px` (arcade button pads, status pills)

---

## 5. Core UI Components

1. **Connection Bar (`.bar`):** Sticky top control bar containing a colour-coded status pill (`Disconnected` / `Connected` / `Unsaved changes`), primary action button, and hardware actions (`Save to board`, `Load defaults`, `Update firmware…`).
2. **Arcade Pad (`.pad`):** Circular `aspect-ratio: 1` button reflecting the control's live RGB colour, note label (`C2`), and state (`idle`, `seen` ring, `on` glowing fill).
3. **Callout Cards:**
   - **Info** (`--accent-p1` left accent): Tips, DAW hints.
   - **Warning** (`--status-warn` left accent): Unplug USB before wiring, Windows single-client MIDI port notice.
   - **Danger** (`--status-danger` left accent): Electrical short hazards (`3V3` pin).
4. **Mode Pills:** Rounded pills displaying the 4 dial modes with a 8px solid LED dot in `--mode-bend`, `--mode-velocity`, `--mode-cc`, or `--mode-transpose`.

---

## 6. Technical & Hardware Diagram Standard (SVG)

All diagrams in `docs/diagrams/` and `site/assets/` follow a strict visual language so they look cohesive in documentation, the website, and printed manuals:

- **Canvas:** Rounded rectangle (`rx="14"`), backdrop `#ECEEF2` (light neutral that remains legible on both light and dark pages — including GitHub Dark Mode).
- **PCB Representation:** Dark matte solder mask `#1E2028` with `#101217` connector housings, `#C9CCD3` brushed metal USB-C shroud, and crisp white `#FFFFFF` silkscreen labels.
- **Wire Routing:** Smooth cubic Bézier curves with `stroke-linecap="round"`. Every wire uses a **double-stroke halo** (`#ECEEF2`, width `13px`) underneath the coloured wire (`7px`) so overlapping wires remain effortlessly traceable.
- **Wire Colours (Standardized):**
  - Ground / Black: `#17181C`
  - Push / Red: `#D3202F`
  - Signal A / Yellow: `#FFD21F` with `#B98A00` outline (for contrast on light grey)
  - Signal B / Blue: `#1F56C4`
  - Plasma Data/Clock Ribbon: `#0070A8` & `#C42462`
- **Accessibility:** Every SVG includes `role="img"`, `<title>`, and `<desc>` with a plain-English description of every connection or state.

---

## 7. Voice, Tone & Microcopy Guidelines

- **Direct & Action-First:** Say *"Unplug USB before wiring"* instead of *"It is recommended that you disconnect power prior to making hardware modifications."*
- **Plain Musical Language:** Prefer *"light"* over *"APA102 LED cluster"*, *"dial"* over *"quadrature rotary encoder"*, and *"note 36 (C2)"* over bare hex unless inside the SysEx reference.
- **Calm, Constructive Errors:** Every error message must state **what happened** and **what to do next** (e.g., *"The board is in use. Close other music software and tabs, then click Connect again."*).
- **Consistency:** Always capitalize **Picade Max MIDI** (product), **Plasma** (lights), **Player 1 / Player 2**, and use `<kbd>` for physical board buttons (`RESET`, `BOOT`).

---

## 8. Accessibility Standards

- Minimum **WCAG 2.1 AA** contrast (≥ 4.5:1 for body text, ≥ 3:1 for large headings and UI borders) in both Light and Dark modes.
- Never convey state by colour alone: pair colour with text labels, icons, or dashed hazard borders (e.g., the red `✕` + dashed box on the `3V3` pin).
- Full keyboard navigability with visible `:focus-visible` outlines (`2px solid var(--accent-p1)` with `2px` offset).
- Respect `@media (prefers-reduced-motion: reduce)` for any LED flash or transition animations in the web UI.
