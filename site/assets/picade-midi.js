// SysEx client for picade-max-midi. The protocol is described in docs/SYSEX_PROTOCOL.md.

const HEADER = [0xf0, 0x7d, 0x50, 0x4d];
const TIMEOUT_MS = 1000;
const CMD = {
  info: 1, getSetting: 2, setSetting: 3, getControl: 4, setControl: 5,
  save: 6, defaults: 7, bootloader: 8, locate: 9,
};
// Commands safe to retry once on transient USB-MIDI timeout.
const RETRYABLE = new Set([
  CMD.info, CMD.getSetting, CMD.setSetting, CMD.getControl, CMD.setControl, CMD.locate,
]);

export const NO_LIGHT = 0x7f;
export const PROTOCOL_VERSION = 1;

// Controls of one player, in firmware order. Player 2 follows player 1.
export const CONTROL_NAMES = [
  'A', 'B', 'X', 'Y', 'Start', 'Select', 'L1', 'R1', 'L2', 'R2', 'L3', 'R3',
  'Hotkey', 'X1', 'X2', 'Up', 'Down', 'Left', 'Right',
];
export const controlName = (id) =>
  `P${id < CONTROL_NAMES.length ? 1 : 2} ${CONTROL_NAMES[id % CONTROL_NAMES.length]}`;

const NOTES = ['C', 'C♯', 'D', 'D♯', 'E', 'F', 'F♯', 'G', 'G♯', 'A', 'A♯', 'B'];
export const noteName = (note) => `${NOTES[note % 12]}${Math.floor(note / 12) - 1}`;

export const toHex = ({ r, g, b }) =>
  '#' + [r, g, b].map((v) => Math.round(v * 255 / 127).toString(16).padStart(2, '0')).join('');

export const fromHex = (hex) => {
  const [r, g, b] = [1, 3, 5].map((i) => Math.round(parseInt(hex.slice(i, i + 2), 16) * 127 / 255));
  return { r, g, b };
};

export class PicadeMidi {
  #input;
  #output;
  #queue = Promise.resolve();
  #waiting = null;

  // onMessage(type, channel, data1, data2) is called for everything played on
  // the board. type is the status byte without its channel, such as 0x90.
  constructor(input, output, onMessage = () => {}) {
    this.#input = input;
    this.#output = output;
    input.onmidimessage = ({ data }) => {
      if (data[0] < 0xf0) {
        onMessage(data[0] & 0xf0, data[0] & 0x0f, data[1], data[2]);
      } else if (HEADER.every((byte, i) => data[i] === byte)) {
        this.#waiting?.([...data.slice(HEADER.length, -1)]);
      }
    };
  }

  close() {
    this.#input.onmidimessage = null;
    // Free the ports: Windows may let only one program use them at a time.
    this.#input.close?.();
    this.#output.close?.();
  }

  #sendOnce(command, args) {
    return new Promise((resolve, reject) => {
      const finish = (callback, value) => {
        clearTimeout(timer);
        this.#waiting = null;
        callback(value);
      };
      const timer = setTimeout(() => finish(reject, new Error('The board did not answer')), TIMEOUT_MS);
      this.#waiting = ([reply, ...body]) => {
        if (reply === (command | 0x40)) finish(resolve, body);
        else if (reply === 0x7f && body[0] === command) finish(reject, new Error('The board rejected that value'));
      };
      this.#output.send([...HEADER, command, ...args, 0xf7]);
    });
  }

  // One request at a time: the board keeps a single reply buffer.
  #request(command, ...args) {
    const run = async () => {
      try {
        return await this.#sendOnce(command, args);
      } catch (error) {
        if (RETRYABLE.has(command) && error.message === 'The board did not answer') {
          return this.#sendOnce(command, args);
        }
        throw error;
      }
    };
    const result = this.#queue.then(run);
    this.#queue = result.catch(() => {});
    return result;
  }

  async info() {
    const [version, controls, settings, lights, fwMajor, fwMinor, fwPatch] = await this.#request(CMD.info);
    const firmwareVersion = fwMajor !== undefined ? `${fwMajor}.${fwMinor}.${fwPatch}` : null;
    return { version, controls, settings, lights, firmwareVersion };
  }

  async getSetting(id) {
    const [, low, high] = await this.#request(CMD.getSetting, id);
    return low | (high << 7);
  }

  setSetting(id, value) { return this.#request(CMD.setSetting, id, value & 0x7f, value >> 7); }

  async getControl(id) {
    const [, channel, note, light, r, g, b] = await this.#request(CMD.getControl, id);
    return { channel, note, light, r, g, b };
  }

  async getControls() {
    const controls = [];
    for (let id = 0; id < CONTROL_NAMES.length * 2; id++) controls.push(await this.getControl(id));
    return controls;
  }

  setControl(id, { channel, note, light, r, g, b }) {
    return this.#request(CMD.setControl, id, channel, note, light, r, g, b);
  }

  save() { return this.#request(CMD.save); }
  defaults() { return this.#request(CMD.defaults); }
  locate(light) { return this.#request(CMD.locate, light); }
  bootloader() { return this.#request(CMD.bootloader, 0x42, 0x4f, 0x4f, 0x54); }
  note(channel, note, velocity) { this.#output.send([0x90 | channel, note, velocity]); }
}

// Asks for MIDI access and returns a PicadeMidi. onGone runs if it is unplugged.
export async function connectBoard({ onMessage, onGone }) {
  if (!navigator.requestMIDIAccess) {
    throw new Error('This browser has no Web MIDI. Use Chrome, Edge or Firefox on a computer.');
  }
  const access = await navigator.requestMIDIAccess({ sysex: true });
  const find = (ports) => [...ports.values()]
    .find((port) => port.name.includes('Picade Max MIDI') && port.state === 'connected');
  const input = find(access.inputs);
  const output = find(access.outputs);
  if (!input || !output) {
    throw new Error('No Picade Max running the MIDI firmware was found. Is it plugged in and updated?');
  }

  const board = new PicadeMidi(input, output, onMessage);
  try {
    await Promise.all([input.open(), output.open()]).catch(() => {
      throw new Error('The board is in use. Close other music software and pages, then try again.');
    });
    const info = await board.info();
    if (info.version !== PROTOCOL_VERSION) {
      throw new Error('This page does not match the firmware version. Install the latest firmware.');
    }
    board.deviceInfo = info;
  } catch (error) {
    board.close();
    throw error;
  }

  access.onstatechange = ({ port }) => {
    if (port.state !== 'disconnected' || (port.id !== input.id && port.id !== output.id)) return;
    access.onstatechange = null;
    onGone();
  };
  return board;
}
