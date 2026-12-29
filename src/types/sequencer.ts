export type KnobAttribute =
  | 'volume'
  | 'pitch'
  | 'attack'
  | 'decay'
  | 'sustain'
  | 'release'
  | 'filter'
  | 'reverb'
  | 'delay';

export interface KnobAttributeMeta {
  key: KnobAttribute;
  label: string;
  shortLabel: string;
  unit: string;
  description: string;
  defaultValue?: number;
  formatValue: (midiVal: number) => string;
}

export interface SampleParams {
  volume: number; // 0..127
  pitch: number; // 0..127 (64 = 0 st, -12..+12 st)
  attack: number; // 0..127
  decay: number; // 0..127
  sustain: number; // 0..127
  release: number; // 0..127
  filter: number; // 0..127
  reverb: number; // 0..127
  delay: number; // 0..127
}

export type SynthVoiceKind =
  | 'kick'
  | 'snare'
  | 'closedHat'
  | 'openHat'
  | 'clap'
  | 'lowTom'
  | 'rim'
  | 'fmPerc';

export type StepLength = 16 | 32 | 64;

export interface SampleTrack {
  index: number; // 0..7 (K1..K8)
  name: string;
  voiceKind: SynthVoiceKind;
  customSampleName: string | null;
  muted: boolean;
  stepLength: StepLength; // per-lane length: 16, 32, or 64 steps
  steps: boolean[]; // always 64 slots allocated (0..63)
  velocities: number[]; // always 64 slots allocated (12..127)
  params: SampleParams;
  accentHex: string;
}

export interface PatternPreset {
  id: string;
  name: string;
  bpm: number;
  swing: number;
  patterns: boolean[][]; // 8 x 16 (tiled or placed into 64 slots)
  velocities?: number[][]; // optional 8 x 16
}

export interface SavedPattern {
  id: string;
  name: string;
  projectTitle?: string;
  savedAt: string;
  bpm: number;
  swing: number;
  tracks: Array<{
    index: number;
    muted: boolean;
    stepLength?: StepLength;
    steps: boolean[];
    velocities: number[];
    params: Partial<SampleParams>;
  }>;
}

export type LedChaseMode = 'glowTrail' | 'invert' | 'pulseOn' | 'offOnly' | 'off';

export interface LedChaseSettings {
  mode: LedChaseMode;
  gatePercent: number; // 15..95 (% of step duration before LED restores)
  autoSelectOnKnobTurn: boolean;
  syncOnEveryEvent: boolean;
  midiOutChannel: number; // 1..16 (1-indexed; raw status = 0xB0 | (ch - 1))
  autoDetectChannel: boolean;
  ledOnValue: number; // 127 or 1
  paceMs: number; // 0..8 ms spacing between bulk USB LED writes
  beatRingPulse: boolean; // pulse physical Speed Dial LED ring (CC 80) on quarter-note beats
}

export type CrossfaderTarget = 'swing' | 'masterVolume' | 'fxMix';
