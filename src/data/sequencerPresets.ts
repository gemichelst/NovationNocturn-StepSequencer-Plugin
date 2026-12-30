import type { KnobAttributeMeta, PatternPreset, SampleTrack } from '../types/sequencer';

export function midiToPitchSemitones(val: number): number {
  const c = Math.max(0, Math.min(127, val));
  return c <= 64 ? ((c - 64) * 12) / 64 : ((c - 64) * 12) / 63;
}

export function midiToPitchRatio(val: number): number {
  return Math.pow(2, midiToPitchSemitones(val) / 12);
}

/** Returns stereo pan in [-1.0, +1.0] (MIDI 64 = exact center 0.0). */
export function midiToPan(val: number): number {
  const c = Math.max(0, Math.min(127, val));
  if (Math.abs(c - 64) < 0.05) return 0;
  return c <= 64 ? (c - 64) / 64 : (c - 64) / 63;
}

/** Returns filter Q resonance in [0.7, 18.0] (MIDI 24 ~= 2.0). */
export function midiToResonanceQ(val: number): number {
  const norm = Math.max(0, Math.min(127, val)) / 127;
  return 0.7 + Math.pow(norm, 1.85) * 17.3;
}

/** Returns sample start offset fraction in [0.0, 0.9]. */
export function midiToStartOffset(val: number): number {
  return (Math.max(0, Math.min(127, val)) / 127) * 0.9;
}

export function formatMidiNoteName(note: number): string {
  const names = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
  const n = Math.max(0, Math.min(127, Math.round(note)));
  const octave = Math.floor(n / 12) - 2; // MIDI 36 = C1
  return `${names[n % 12]}${octave}`;
}

export function computeGcd(a: number, b: number): number {
  let x = Math.abs(Math.round(a));
  let y = Math.abs(Math.round(b));
  while (y !== 0) {
    const t = y;
    y = x % y;
    x = t;
  }
  return x || 1;
}

export function computeLcm(a: number, b: number): number {
  if (a <= 0 || b <= 0) return 16;
  return Math.round((a * b) / computeGcd(a, b));
}

export function computeTracksLoopSteps(tracks: SampleTrack[]): number {
  const lengths = tracks.map((t) => t.stepLength);
  let lcm: number = lengths[0] ?? 16;
  for (let i = 1; i < lengths.length; i++) {
    lcm = computeLcm(lcm, lengths[i]);
  }
  return Math.max(16, Math.min(64, lcm));
}

export const KNOB_ATTRIBUTES: KnobAttributeMeta[] = [
  // ---- Bank 1 (9 primary attributes) ----
  {
    key: 'volume',
    bank: 1,
    label: 'Volume',
    shortLabel: 'VOL',
    unit: '%',
    description: 'Sample output level before master bus.',
    defaultValue: 100,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
  {
    key: 'pitch',
    bank: 1,
    label: 'Sample Pitch',
    shortLabel: 'PCH',
    unit: 'st',
    description: 'Pitch shift -12 to +12 st (hold SHIFT on K1-K8 for fine cents tuning).',
    defaultValue: 64,
    ringMode: 'centerZero',
    formatValue: (v) => {
      const c = Math.max(0, Math.min(127, v));
      if (Math.abs(c - 64) < 0.04) return '0 st';
      const st = midiToPitchSemitones(c);
      const sign = st > 0 ? '+' : '';
      return Math.abs(st - Math.round(st)) < 0.04
        ? `${sign}${Math.round(st)} st`
        : `${sign}${st.toFixed(2)} st`;
    },
  },
  {
    key: 'attack',
    bank: 1,
    label: 'ADSR Attack',
    shortLabel: 'ATK',
    unit: 'ms',
    description: 'Envelope rise time from trigger to peak.',
    defaultValue: 0,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round(1 + Math.pow(v / 127, 2) * 499)}ms`,
  },
  {
    key: 'decay',
    bank: 1,
    label: 'ADSR Decay',
    shortLabel: 'DEC',
    unit: 'ms',
    description: 'Time from peak down to sustain level.',
    defaultValue: 40,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round(15 + Math.pow(v / 127, 2) * 1485)}ms`,
  },
  {
    key: 'sustain',
    bank: 1,
    label: 'ADSR Sustain',
    shortLabel: 'SUS',
    unit: '%',
    description: 'Held envelope level after decay.',
    defaultValue: 0,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
  {
    key: 'release',
    bank: 1,
    label: 'ADSR Release',
    shortLabel: 'REL',
    unit: 'ms',
    description: 'Tail fade-out after envelope hold.',
    defaultValue: 28,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round(15 + Math.pow(v / 127, 2) * 1985)}ms`,
  },
  {
    key: 'filter',
    bank: 1,
    label: 'Filter Cutoff',
    shortLabel: 'FLT',
    unit: 'Hz',
    description: 'Low-pass filter cutoff frequency.',
    defaultValue: 118,
    ringMode: 'minMax',
    formatValue: (v) => {
      const hz = 80 * Math.pow(18000 / 80, v / 127);
      return hz >= 1000 ? `${(hz / 1000).toFixed(1)}kHz` : `${Math.round(hz)}Hz`;
    },
  },
  {
    key: 'reverb',
    bank: 1,
    label: 'FX Reverb',
    shortLabel: 'REV',
    unit: '%',
    description: 'Send amount to stereo studio reverb.',
    defaultValue: 0,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
  {
    key: 'delay',
    bank: 1,
    label: 'FX Delay',
    shortLabel: 'DLY',
    unit: '%',
    description: 'Send amount to tempo-synced delay.',
    defaultValue: 0,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },

  // ---- Bank 2 (4 sound-shaping attributes, v1.0.0) ----
  {
    key: 'pan',
    bank: 2,
    label: 'Stereo Pan',
    shortLabel: 'PAN',
    unit: '%',
    description: 'Stereo placement from -100% L to +100% R (center default at 64).',
    defaultValue: 64,
    ringMode: 'centerZero',
    formatValue: (v) => {
      const pct = Math.round(midiToPan(v) * 100);
      if (pct === 0) return 'C';
      return pct < 0 ? `${Math.abs(pct)}% L` : `${pct}% R`;
    },
  },
  {
    key: 'resonance',
    bank: 2,
    label: 'Filter Resonance',
    shortLabel: 'RES',
    unit: 'Q',
    description: 'Low-pass resonance Q (0.7 clean to 18.0 acid squelch).',
    defaultValue: 24,
    ringMode: 'minMax',
    formatValue: (v) => `Q ${midiToResonanceQ(v).toFixed(1)}`,
  },
  {
    key: 'drive',
    bank: 2,
    label: 'Drive / Crush',
    shortLabel: 'DRV',
    unit: '%',
    description: '0-63: analog soft-clip saturation; 64-127: adds lo-fi bit & sample-rate crush.',
    defaultValue: 0,
    ringMode: 'minMax',
    formatValue: (v) => {
      const r = Math.round(v);
      if (r <= 0) return 'Off';
      if (r < 64) return `Sat ${Math.round((r / 63) * 100)}%`;
      return `Crush ${Math.round(((r - 63) / 64) * 100)}%`;
    },
  },
  {
    key: 'startOffset',
    bank: 2,
    label: 'Sample Start',
    shortLabel: 'STR',
    unit: '%',
    description: 'Scrubs sample start offset 0-90% for chopping and transient shaping.',
    defaultValue: 0,
    ringMode: 'minMax',
    formatValue: (v) => `${Math.round(midiToStartOffset(v) * 100)}%`,
  },
];

export const KNOB_ATTRIBUTES_BANK1 = KNOB_ATTRIBUTES.filter((a) => a.bank === 1);
export const KNOB_ATTRIBUTES_BANK2 = KNOB_ATTRIBUTES.filter((a) => a.bank === 2);

// Hardware autocrap MIDI map constants (from nocturn-midi.json, Channel 13)
export const NOCTURN_MIDI = {
  channel: 13,
  knobInBase: 64, // CC 64..71
  knobOutBase: 64, // CC 64..71 (LED rings)
  knobTouchBase: 95, // CC 95..102 (nocturn-midi.json)
  knobTouchOscBase: 96, // CC 96..103 (nocturn-osc.json fallback)
  buttonInBase: 112, // CC 112..127
  buttonOutBase: 112, // CC 112..127 (Button LEDs)
  speedDialIn: 74,
  speedDialOut: 80, // LED ring
  speedDialButtonIn: 81,
  speedDialTouchIn: 82,
  xfaderCoarseIn: 72,
  xfaderFineIn: 73,
  xfaderTouchIn: 83,
  // Direct USB LED ring mode prefix byte values (Novation Nocturn protocol)
  usbRingModeMinMax: 0x00,
  usbRingModeMaxMin: 0x10,
  usbRingModeCenterZero: 0x20,
  usbRingModeSingleDot: 0x30,
  usbRingModeSingleDot2: 0x40,
} as const;

const strToPattern = (str: string): boolean[] =>
  str
    .replace(/\s+/g, '')
    .split('')
    .slice(0, 16)
    .map((ch) => ch === 'x' || ch === 'X' || ch === '1');

export const PATTERN_PRESETS: PatternPreset[] = [
  {
    id: 'house',
    name: 'House 4/4',
    bpm: 124,
    swing: 12,
    patterns: [
      strToPattern('x... x... x... x...'),
      strToPattern('.... x... .... x...'),
      strToPattern('..x. ..x. ..x. ..x.'),
      strToPattern('.... ..x. .... ..x.'),
      strToPattern('.... x... .... x..x'),
      strToPattern('...x ..x. .... .x..'),
      strToPattern('..x. .... .x.. ....'),
      strToPattern('x... ...x ..x. ....'),
    ],
  },
  {
    id: 'boombap',
    name: 'Boom-Bap',
    bpm: 92,
    swing: 32,
    patterns: [
      strToPattern('x... ..x. ..x. ....'),
      strToPattern('.... x... .... x...'),
      strToPattern('x.x. x.x. x.x. x.xx'),
      strToPattern('.... .... ..x. ....'),
      strToPattern('.... x... .... x...'),
      strToPattern('.... .... ...x ..x.'),
      strToPattern('..x. .... .x.. ....'),
      strToPattern('x... .... .... ....'),
    ],
  },
  {
    id: 'electro',
    name: 'Electro 808',
    bpm: 128,
    swing: 8,
    patterns: [
      strToPattern('x..x ..x. .... x...'),
      strToPattern('.... x... .... x...'),
      strToPattern('xxxx xxxx xxxx xxxx'),
      strToPattern('..x. .... ..x. ...x'),
      strToPattern('.... x... ..x. x..x'),
      strToPattern('.x.. .... .x.. ....'),
      strToPattern('x... .x.. ..x. ....'),
      strToPattern('..x. ...x .x.. .x..'),
    ],
  },
  {
    id: 'techno',
    name: 'Minimal Techno',
    bpm: 132,
    swing: 5,
    patterns: [
      strToPattern('x... x... x... x...'),
      strToPattern('.... .... .... ....'),
      strToPattern('..x. ..x. ..x. ..x.'),
      strToPattern('..x. ..x. ..x. .xx.'),
      strToPattern('.... x... .... x...'),
      strToPattern('...x .... ..x. ....'),
      strToPattern('x..x ..x. .x.. ...x'),
      strToPattern('.x.. ...x .x.. ..x.'),
    ],
  },
  {
    id: 'empty',
    name: 'Empty Pattern',
    bpm: 120,
    swing: 0,
    patterns: Array.from({ length: 8 }, () => Array(16).fill(false)),
  },
];

export const DEFAULT_STEP_VELOCITY = 96;
export const MAX_STEPS = 64;
export const STEP_LENGTHS = [16, 32, 64] as const;

export const DEFAULT_LED_CHASE_SETTINGS = {
  mode: 'glowTrail' as const,
  gatePercent: 65,
  autoSelectOnKnobTurn: true,
  syncOnEveryEvent: true,
  midiOutChannel: 14,
  autoDetectChannel: true,
  ledOnValue: 127,
  paceMs: 2,
  beatRingPulse: true,
  // v1.0.0 defaults
  encoderMode: 'raw' as const,
  transportBackend: 'auto' as const,
  midiNoteOutEnabled: true,
  midiNotePerLaneChannels: false,
  midiNoteGlobalChannel: 10,
};

function makeVelocities(steps: boolean[]): number[] {
  return steps.map((on, i) => {
    if (!on) return DEFAULT_STEP_VELOCITY;
    return i % 4 === 0 ? 114 : 94;
  });
}

export function expandTo64Steps(src: boolean[], tileWhenExpanding = true): boolean[] {
  const out = Array(MAX_STEPS).fill(false);
  const len = Math.max(1, src.length);
  for (let i = 0; i < MAX_STEPS; i++) {
    if (i < src.length) {
      out[i] = Boolean(src[i]);
    } else if (tileWhenExpanding) {
      out[i] = Boolean(src[i % len]);
    }
  }
  return out;
}

export function expandTo64Velocities(src: number[], steps64: boolean[]): number[] {
  const out = Array(MAX_STEPS).fill(DEFAULT_STEP_VELOCITY);
  const len = Math.max(1, src.length);
  for (let i = 0; i < MAX_STEPS; i++) {
    const raw = i < src.length ? src[i] : src[i % len];
    if (typeof raw === 'number' && !Number.isNaN(raw)) {
      out[i] = Math.max(12, Math.min(127, Math.round(raw)));
    } else {
      out[i] = steps64[i] && i % 4 === 0 ? 114 : DEFAULT_STEP_VELOCITY;
    }
  }
  return out;
}

export function createInitialTracks(): SampleTrack[] {
  const house = PATTERN_PRESETS[0].patterns;
  const makeTrack = (
    index: number,
    name: string,
    voiceKind: SampleTrack['voiceKind'],
    accentHex: string,
    basePattern: boolean[],
    params: SampleTrack['params']
  ): SampleTrack => {
    const steps64 = expandTo64Steps(basePattern, true);
    return {
      index,
      name,
      voiceKind,
      customSampleName: null,
      muted: false,
      stepLength: 16,
      steps: steps64,
      velocities: expandTo64Velocities(makeVelocities(basePattern), steps64),
      midiNote: 36 + index, // GM C1..G1 (36..43)
      outputRoute: 'main',
      accentHex,
      params,
    };
  };

  return [
    makeTrack(0, 'Kick', 'kick', '#f59e0b', house[0], {
      volume: 112, pitch: 64, attack: 0, decay: 44, sustain: 0, release: 28, filter: 118, reverb: 6, delay: 0,
      pan: 64, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(1, 'Snare', 'snare', '#fb923c', house[1], {
      volume: 96, pitch: 64, attack: 0, decay: 38, sustain: 0, release: 24, filter: 108, reverb: 24, delay: 8,
      pan: 64, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(2, 'Closed Hat', 'closedHat', '#facc15', house[2], {
      volume: 82, pitch: 64, attack: 0, decay: 18, sustain: 0, release: 12, filter: 122, reverb: 14, delay: 18,
      pan: 56, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(3, 'Open Hat', 'openHat', '#eab308', house[3], {
      volume: 78, pitch: 64, attack: 0, decay: 58, sustain: 10, release: 42, filter: 120, reverb: 22, delay: 24,
      pan: 72, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(4, 'Clap', 'clap', '#f97316', house[4], {
      volume: 90, pitch: 64, attack: 2, decay: 40, sustain: 0, release: 30, filter: 104, reverb: 34, delay: 14,
      pan: 68, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(5, 'Low Tom', 'lowTom', '#fb7185', house[5], {
      volume: 88, pitch: 64, attack: 0, decay: 52, sustain: 0, release: 36, filter: 86, reverb: 20, delay: 12,
      pan: 52, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(6, 'Rimshot', 'rim', '#38bdf8', house[6], {
      volume: 84, pitch: 64, attack: 0, decay: 22, sustain: 0, release: 14, filter: 112, reverb: 28, delay: 32,
      pan: 76, resonance: 24, drive: 0, startOffset: 0,
    }),
    makeTrack(7, 'FM Perc', 'fmPerc', '#34d399', house[7], {
      volume: 76, pitch: 64, attack: 0, decay: 34, sustain: 6, release: 26, filter: 100, reverb: 36, delay: 42,
      pan: 58, resonance: 24, drive: 0, startOffset: 0,
    }),
  ];
}
