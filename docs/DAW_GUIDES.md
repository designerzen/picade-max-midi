# Picade Max MIDI — DAW Setup Guides

Picade Max MIDI is a **class-compliant USB-MIDI** device—no drivers are required on Windows, macOS, or Linux.

> [!NOTE]
> **Windows Users:** Close the Web Configurator and Test browser tabs before launching your DAW. Standard Windows MIDI drivers allow only one application to open the port at a time.

### Default Note Mapping
- **Player 1:** Notes **36 – 54** (C2 – F♯3) on Channel 1 — aligns with standard Drum Racks.
- **Player 2:** Notes **55 – 73** (G3 – C♯5) on Channel 1 (or Channel 2 with the *2-Player Split Duet* template).
- **MIDI-In Lighting:** Send Note On (velocity 1–127) to **Picade Max MIDI** to light the corresponding button; Note Off (or velocity 0) turns it off.

---

## Ableton Live

### 1. Enable MIDI Ports
1. Open **Settings / Preferences → Link, Tempo & MIDI**.
2. Under **MIDI Ports**:
   - **Input: Picade Max MIDI** → enable **Track** (for playing notes/pitch bend/CC) and optionally **Remote** (for MIDI mapping knobs/transport).
   - **Output: Picade Max MIDI** → enable **Track** (required for LED light feedback).

### 2. Play a Drum Rack
1. Create a MIDI Track and drop a **Drum Rack** onto it.
2. Set **MIDI From** to **Picade Max MIDI** (All Channels) and arm the track.
3. Player 1 `A` triggers C1/Note 36 (Kick), `B` triggers Note 37, and so on.

### 3. Light Show from MIDI Clips
1. Create a dedicated MIDI Track named `Picade Lights`.
2. Set **MIDI To** → **Picade Max MIDI** (Ch. 1, or any channel when *Lights listen to: All channels* is enabled).
3. Copy your drum or melody MIDI clips onto this track—velocity controls LED brightness smoothly.

---

## Logic Pro & GarageBand

### 1. Play Instruments
1. Plug in **Picade Max MIDI**—macOS CoreMIDI detects it automatically.
2. Create a **Software Instrument** track (e.g., Drum Machine Designer or Alchemy), select it, and press buttons.
3. To verify MIDI input in Logic Pro, check **Logic Pro → Settings → MIDI → Inputs** and ensure **Picade Max MIDI** is ticked.

### 2. Send MIDI Out to Lights (Logic Pro)
1. Create an **External MIDI** track (uncheck *Use External Instrument plug-in*).
2. In the **Library** or **Track Inspector**, set **Port** to **Picade Max MIDI** and **Channel** to **1**.
3. Place or alias MIDI regions with notes 36–73 on this track to drive the Plasma LEDs in sync with your arrangement.

---

## FL Studio

### 1. Enable Input & Output
1. Open **Options → MIDI Settings**.
2. Under **Input**, select **Picade Max MIDI** and click **Enable**.
3. Under **Output**, select **Picade Max MIDI** and assign a **Port** number (e.g., `Port 10`).

### 2. Play FPC or Synths
1. Load **FPC** (or any Channel Rack instrument) and press buttons to play immediately.
2. For two-player simultaneous instruments, apply the **2-Player Split Duet** template in the Web Configurator, right-click two channels in FL Studio's Channel Rack, and lock them to **Picade Max MIDI → Channel 1** and **Channel 2**.

### 3. Drive Plasma Lights with MIDI Out
1. Add a **MIDI Out** plugin to the Channel Rack.
2. Set its **Port** to match the output port you assigned (`10`) and **Channel** to `1`.
3. Sequence notes 36–73 in the Piano Roll to animate the arcade buttons.

---

## Bitwig Studio

### 1. Add Controller
1. Open **Settings → Controllers → Add Controller**.
2. Choose **Generic → MIDI Keyboard** and select **Picade Max MIDI** for both Input and Output.

### 2. Send MIDI Feedback to Lights
1. Add a **HW Instrument** device on a track (or a separate light track).
2. Set **MIDI Output** to **Picade Max MIDI**.
3. Notes routed through that track will illuminate the matching Plasma buttons with velocity-scaled brightness.
