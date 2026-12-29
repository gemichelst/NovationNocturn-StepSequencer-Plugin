import type { KnobAttributeMeta, PatternPreset, SampleTrack } from '../types/sequencer';

export function midiToPitchSemitones(val: number): number {
  const c = Math.max(0, Math.min(127, val));
  return c <= 64 ? ((c - 64) * 12) / 64 : ((c - 64) * 12) / 63;
}

export function midiToPitchRatio(val: number): number {
  return Math.pow(2, midiToPitchSemitones(val) / 12);
}

export const KNOB_ATTRIBUTES: KnobAttributeMeta[] = [
  {
    key: 'volume',
    label: 'Volume',
    shortLabel: 'VOL',
    unit: '%',
    description: 'Sample output level before master bus.',
    defaultValue: 100,
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
  {
    key: 'pitch',
    label: 'Sample Pitch',
    shortLabel: 'PCH',
    unit: 'st',
    description: 'Pitch shift from -12 to +12 semitones (default 0 st at MIDI 64).',
    defaultValue: 64,
    formatValue: (v) => {
      const c = Math.max(0, Math.min(127, Math.round(v)));
      if (c === 64) return '0 st';
      const st = midiToPitchSemitones(c);
      const sign = st > 0 ? '+' : '';
      return Math.abs(st - Math.round(st)) < 0.05
        ? `${sign}${Math.round(st)} st`
        : `${sign}${st.toFixed(1)} st`;
    },
  },
  {
    key: 'attack',
    label: 'ADSR Attack',
    shortLabel: 'ATK',
    unit: 'ms',
    description: 'Envelope rise time from trigger to peak.',
    defaultValue: 0,
    formatValue: (v) => `${Math.round(1 + Math.pow(v / 127, 2) * 499)}ms`,
  },
  {
    key: 'decay',
    label: 'ADSR Decay',
    shortLabel: 'DEC',
    unit: 'ms',
    description: 'Time from peak down to sustain level.',
    formatValue: (v) => `${Math.round(15 + Math.pow(v / 127, 2) * 1485)}ms`,
  },
  {
    key: 'sustain',
    label: 'ADSR Sustain',
    shortLabel: 'SUS',
    unit: '%',
    description: 'Held envelope level after decay.',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
  {
    key: 'release',
    label: 'ADSR Release',
    shortLabel: 'REL',
    unit: 'ms',
    description: 'Tail fade-out after envelope hold.',
    formatValue: (v) => `${Math.round(15 + Math.pow(v / 127, 2) * 1985)}ms`,
  },
  {
    key: 'filter',
    label: 'Filter Cutoff',
    shortLabel: 'FLT',
    unit: 'Hz',
    description: 'Low-pass filter cutoff frequency.',
    formatValue: (v) => {
      const hz = 80 * Math.pow(18000 / 80, v / 127);
      return hz >= 1000 ? `${(hz / 1000).toFixed(1)}kHz` : `${Math.round(hz)}Hz`;
    },
  },
  {
    key: 'reverb',
    label: 'FX Reverb',
    shortLabel: 'REV',
    unit: '%',
    description: 'Send amount to stereo studio reverb.',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
  {
    key: 'delay',
    label: 'FX Delay',
    shortLabel: 'DLY',
    unit: '%',
    description: 'Send amount to tempo-synced delay.',
    formatValue: (v) => `${Math.round((v / 127) * 100)}%`,
  },
];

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
      strToPattern('x... x... x... x...'), // Kick
      strToPattern('.... x... .... x...'), // Snare
      strToPattern('..x. ..x. ..x. ..x.'), // Closed Hat
      strToPattern('.... ..x. .... ..x.'), // Open Hat
      strToPattern('.... x... .... x..x'), // Clap
      strToPattern('...x ..x. .... .x..'), // Low Tom
      strToPattern('..x. .... .x.. ....'), // Rim
      strToPattern('x... ...x ..x. ....'), // FM Perc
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
  // In Rust autocrap configs "channel": 13 is 0-indexed (0xB0 | 13 = 0xBD = MIDI Ch 14).
  // Auto-detect will lock onto whatever channel the hardware actually sends.
  midiOutChannel: 14,
  autoDetectChannel: true,
  ledOnValue: 127,
  paceMs: 2,
  beatRingPulse: true,
};

function makeVelocities(steps: boolean[]): number[] {
  return steps.map((on, i) => {
    if (!on) return DEFAULT_STEP_VELOCITY;
    return i % 4 === 0 ? 114 : 94;
  });
}

/** Pads a 16/32/64-step array cleanly to 64 steps (repeating the base bar into upper bars if shorter). */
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
      accentHex,
      params,
    };
  };

  return [
    makeTrack(0, 'Kick', 'kick', '#f59e0b', house[0], {
      volume: 112, pitch: 64, attack: 0, decay: 44, sustain: 0, release: 28, filter: 118, reverb: 6, delay: 0,
    }),
    makeTrack(1, 'Snare', 'snare', '#fb923c', house[1], {
      volume: 96, pitch: 64, attack: 0, decay: 38, sustain: 0, release: 24, filter: 108, reverb: 24, delay: 8,
    }),
    makeTrack(2, 'Closed Hat', 'closedHat', '#facc15', house[2], {
      volume: 82, pitch: 64, attack: 0, decay: 18, sustain: 0, release: 12, filter: 122, reverb: 14, delay: 18,
    }),
    makeTrack(3, 'Open Hat', 'openHat', '#eab308', house[3], {
      volume: 78, pitch: 64, attack: 0, decay: 58, sustain: 10, release: 42, filter: 120, reverb: 22, delay: 24,
    }),
    makeTrack(4, 'Clap', 'clap', '#f97316', house[4], {
      volume: 90, pitch: 64, attack: 2, decay: 40, sustain: 0, release: 30, filter: 104, reverb: 34, delay: 14,
    }),
    makeTrack(5, 'Low Tom', 'lowTom', '#fb7185', house[5], {
      volume: 88, pitch: 64, attack: 0, decay: 52, sustain: 0, release: 36, filter: 86, reverb: 20, delay: 12,
    }),
    makeTrack(6, 'Rimshot', 'rim', '#38bdf8', house[6], {
      volume: 84, pitch: 64, attack: 0, decay: 22, sustain: 0, release: 14, filter: 112, reverb: 28, delay: 32,
    }),
    makeTrack(7, 'FM Perc', 'fmPerc', '#34d399', house[7], {
      volume: 76, pitch: 64, attack: 0, decay: 34, sustain: 6, release: 26, filter: 100, reverb: 36, delay: 42,
    }),
  ];
}
