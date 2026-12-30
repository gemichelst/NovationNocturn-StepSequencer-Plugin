export type KnobAttribute =
  | 'volume'
  | 'pitch'
  | 'attack'
  | 'decay'
  | 'sustain'
  | 'release'
  | 'filter'
  | 'reverb'
  | 'delay'
  // Bank 2 attributes (v1.0.0)
  | 'pan'
  | 'resonance'
  | 'drive'
  | 'startOffset';

export type KnobBank = 1 | 2;

export type LedRingMode = 'minMax' | 'centerZero' | 'singleDot';

export type EncoderMode = 'raw' | 'accumulate';

export type OutputRoute = 'main' | 'aux' | 'both';

export type TransportBackend = 'auto' | 'directUsb' | 'autocrapMidi' | 'osc';

export interface KnobAttributeMeta {
  key: KnobAttribute;
  bank: KnobBank;
  label: string;
  shortLabel: string;
  unit: string;
  description: string;
  defaultValue: number;
  ringMode: LedRingMode;
  formatValue: (midiVal: number) => string;
}

export interface SampleParams {
  // Bank 1 (0..127, floats allowed internally for 0.1x SHIFT fine-tune)
  volume: number;
  pitch: number; // 64 = 0 st, -12..+12 st
  attack: number;
  decay: number;
  sustain: number;
  release: number;
  filter: number;
  reverb: number;
  delay: number;
  // Bank 2 (v1.0.0)
  pan: number; // 64 = Center (-100% L .. +100% R)
  resonance: number; // 0..127 -> Q 0.7..18.0 (default 24 ~= 2.0)
  drive: number; // 0..63 soft-clip saturation, 64..127 + lo-fi bitcrush
  startOffset: number; // 0..127 -> 0%..90% sample start offset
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
  midiNote: number; // 0..127 (default GM C1..G1 = 36..43)
  outputRoute: OutputRoute; // Main / Aux (Out 1-8) / Both
  accentHex: string;
}

export interface PatternPreset {
  id: string;
  name: string;
  bpm: number;
  swing: number;
  patterns: boolean[][]; // 8 x 16
  velocities?: number[][];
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
    midiNote?: number;
    outputRoute?: OutputRoute;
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
  midiOutChannel: number; // 1..16 (hardware LED feedback channel)
  autoDetectChannel: boolean;
  ledOnValue: number; // 127 or 1
  paceMs: number; // 0..8 ms spacing between bulk USB LED writes
  beatRingPulse: boolean; // pulse physical Speed Dial LED ring (CC 80) on quarter-note beats
  // v1.0.0 additions
  encoderMode: EncoderMode; // 'raw' relative delta (zero jump) vs 'accumulate'
  transportBackend: TransportBackend; // direct USB vs autocrap MIDI/OSC
  midiNoteOutEnabled: boolean; // emit live sequenced MIDI notes
  midiNotePerLaneChannels: boolean; // false = single channel, true = Ch 1..8 per lane
  midiNoteGlobalChannel: number; // 1..16 (default 10 for GM drums)
}

export type CrossfaderTarget = 'swing' | 'masterVolume' | 'fxMix';
