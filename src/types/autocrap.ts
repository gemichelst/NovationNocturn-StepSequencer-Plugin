export type RelativeMode = 'Accumulate' | 'Raw';
export type OnOffMode = 'Momentary' | 'Toggle' | 'Raw';

export type CtrlKind =
  | { Relative: { mode: RelativeMode } }
  | { OnOff: { mode: OnOffMode } }
  | 'EightBit';

export interface MidiSpec {
  channel: number;
  kind: 'Cc' | 'Note' | 'CoarseFine' | string;
  num: number;
}

export interface MappingDefinition {
  name: string;
  ctrl_in_num?: number;
  ctrl_out_num?: number;
  ctrl_in_sequence?: number[];
  ctrl_kind: CtrlKind;
  midi?: MidiSpec;
  midi_num?: number;
  midi_kind?: string;
}

export type MappingEntry =
  | { Range: { count: number; mapping: MappingDefinition } }
  | { Single: MappingDefinition };

export interface MidiInterfaceConfig {
  Midi: {
    client_name: string;
    out_port: { Virtual: string } | string;
    in_port: { Virtual: string } | string;
  };
}

export interface OscInterfaceConfig {
  Osc: {
    host_addr: string;
    out_addr: string;
    in_addr: string;
  };
}

export type InterfaceConfig = MidiInterfaceConfig | OscInterfaceConfig;

export interface AutocrapConfig {
  vendor_id: number;
  product_id: number;
  in_endpoint: number;
  out_endpoint: number;
  interface: InterfaceConfig;
  mappings: MappingEntry[];
}

export interface ExpandedControl {
  id: string;
  name: string;
  oscAddr: string;
  logicType: 'RelativeLogic' | 'OnOffLogic' | 'EightBitLogic';
  mode: string;
  ctrlInNum: number | null;
  ctrlOutNum: number | null;
  ctrlInSequence: number[] | null;
  midiChannel: number | null;
  midiKind: string;
  midiNum: number | null;
}

export interface SignalLogEntry {
  id: string;
  timestamp: string;
  direction: 'IN' | 'OUT';
  controlName: string;
  oscAddr: string;
  rawPacket: string;
  midiSummary: string;
  oscSummary: string;
  value: number;
  endpoint: string;
}

export interface DaemonLogFile {
  name: string;
  createdAt: string;
  sizeBytes: number;
}

export interface PlistSettings {
  userName: string;
  basePath: string;
  vst3Path: string;
  auPath: string;
  standalonePath: string;
  binPath: string;
  stdoutPath: string;
  stderrPath: string;
  label: string;
  vendorId: number;
  productId: number;
  configPath: string;
}

export type PresetKey = 'nocturn-midi' | 'nocturn-osc' | 'nocturn-osc-raw';
