import type { AutocrapConfig, PresetKey } from '../types/autocrap';

export const PRESET_CONFIGS: Record<PresetKey, { label: string; filename: string; description: string; config: AutocrapConfig }> = {
  'nocturn-midi': {
    label: 'MIDI (Virtual)',
    filename: 'nocturn-midi.json',
    description: 'Default config launched by novationNocturn script. Virtual MIDI port "autocrap" on Channel 13.',
    config: {
      vendor_id: 4661,
      product_id: 10,
      in_endpoint: 1,
      out_endpoint: 2,
      interface: {
        Midi: {
          client_name: 'autocrap',
          out_port: { Virtual: 'autocrap' },
          in_port: { Virtual: 'autocrap' },
        },
      },
      mappings: [
        {
          Range: {
            count: 8,
            mapping: {
              name: 'knob{i}',
              ctrl_in_num: 64,
              ctrl_out_num: 64,
              ctrl_kind: { Relative: { mode: 'Accumulate' } },
              midi: { channel: 13, kind: 'Cc', num: 64 },
            },
          },
        },
        {
          Range: {
            count: 8,
            mapping: {
              name: 'knob{i}Touch',
              ctrl_in_num: 95,
              ctrl_kind: { OnOff: { mode: 'Momentary' } },
              midi: { channel: 13, kind: 'Cc', num: 95 },
            },
          },
        },
        {
          Range: {
            count: 16,
            mapping: {
              name: 'button{i}',
              ctrl_in_num: 112,
              ctrl_out_num: 112,
              ctrl_kind: { OnOff: { mode: 'Toggle' } },
              midi: { channel: 13, kind: 'Cc', num: 112 },
            },
          },
        },
        {
          Single: {
            name: 'xfader',
            ctrl_in_sequence: [72, 73],
            ctrl_kind: 'EightBit',
            midi: { channel: 13, kind: 'Cc', num: 72 },
          },
        },
        {
          Single: {
            name: 'xfaderTouch',
            ctrl_in_num: 83,
            ctrl_kind: { OnOff: { mode: 'Momentary' } },
            midi: { channel: 13, kind: 'Cc', num: 83 },
          },
        },
        {
          Single: {
            name: 'speedDial',
            ctrl_in_num: 74,
            ctrl_out_num: 80,
            ctrl_kind: { Relative: { mode: 'Accumulate' } },
            midi: { channel: 13, kind: 'Cc', num: 74 },
          },
        },
        {
          Single: {
            name: 'speedDialTouch',
            ctrl_in_num: 82,
            ctrl_kind: { OnOff: { mode: 'Momentary' } },
            midi: { channel: 13, kind: 'Cc', num: 82 },
          },
        },
        {
          Single: {
            name: 'speedDialButton',
            ctrl_in_num: 81,
            ctrl_kind: { OnOff: { mode: 'Momentary' } },
            midi: { channel: 13, kind: 'Cc', num: 81 },
          },
        },
      ],
    },
  },
  'nocturn-osc': {
    label: 'OSC (Accumulate)',
    filename: 'nocturn-osc.json',
    description: 'Bridges Nocturn controls to local UDP OSC endpoints (9900/9901/9902) with accumulated knob & toggle button states.',
    config: {
      vendor_id: 4661,
      product_id: 10,
      in_endpoint: 1,
      out_endpoint: 2,
      interface: {
        Osc: {
          host_addr: '127.0.0.1:9900',
          out_addr: '127.0.0.1:9901',
          in_addr: '127.0.0.1:9902',
        },
      },
      mappings: [
        {
          Range: {
            count: 8,
            mapping: {
              name: 'knob{i}',
              ctrl_in_num: 64,
              ctrl_out_num: 64,
              midi_num: 0,
              ctrl_kind: { Relative: { mode: 'Accumulate' } },
              midi_kind: 'Cc',
            },
          },
        },
        {
          Range: {
            count: 8,
            mapping: {
              name: 'knobTouch{i}',
              ctrl_in_num: 96,
              midi_num: 0,
              ctrl_kind: { OnOff: { mode: 'Momentary' } },
              midi_kind: 'Cc',
            },
          },
        },
        {
          Range: {
            count: 16,
            mapping: {
              name: 'button{i}',
              ctrl_in_num: 112,
              ctrl_out_num: 112,
              midi_num: 0,
              ctrl_kind: { OnOff: { mode: 'Toggle' } },
              midi_kind: 'Cc',
            },
          },
        },
        {
          Single: {
            name: 'xfader',
            ctrl_in_sequence: [72, 73],
            midi_num: 20,
            ctrl_kind: 'EightBit',
            midi_kind: 'CoarseFine',
          },
        },
        {
          Single: {
            name: 'xfaderTouch',
            ctrl_in_num: 83,
            midi_num: 20,
            ctrl_kind: { OnOff: { mode: 'Momentary' } },
            midi_kind: 'Cc',
          },
        },
        {
          Single: {
            name: 'speedDial',
            ctrl_in_num: 74,
            ctrl_out_num: 80,
            midi_num: 10,
            ctrl_kind: { Relative: { mode: 'Accumulate' } },
            midi_kind: 'Cc',
          },
        },
        {
          Single: {
            name: 'speedDialButton',
            ctrl_in_num: 81,
            midi_num: 10,
            ctrl_kind: { OnOff: { mode: 'Momentary' } },
            midi_kind: 'Cc',
          },
        },
      ],
    },
  },
  'nocturn-osc-raw': {
    label: 'OSC (Raw)',
    filename: 'nocturn-osc-raw.json',
    description: 'Forwards raw relative deltas and raw button events over OSC (127.0.0.1:9900–9902).',
    config: {
      vendor_id: 4661,
      product_id: 10,
      in_endpoint: 1,
      out_endpoint: 2,
      interface: {
        Osc: {
          host_addr: '127.0.0.1:9900',
          out_addr: '127.0.0.1:9901',
          in_addr: '127.0.0.1:9902',
        },
      },
      mappings: [
        {
          Range: {
            count: 8,
            mapping: {
              name: 'knob{i}',
              ctrl_in_num: 64,
              ctrl_out_num: 64,
              midi_num: 0,
              ctrl_kind: { Relative: { mode: 'Raw' } },
              midi_kind: 'Cc',
            },
          },
        },
        {
          Range: {
            count: 8,
            mapping: {
              name: 'knobTouch{i}',
              ctrl_in_num: 96,
              midi_num: 0,
              ctrl_kind: { OnOff: { mode: 'Momentary' } },
              midi_kind: 'Cc',
            },
          },
        },
        {
          Range: {
            count: 16,
            mapping: {
              name: 'button{i}',
              ctrl_in_num: 112,
              ctrl_out_num: 112,
              midi_num: 0,
              ctrl_kind: { OnOff: { mode: 'Raw' } },
              midi_kind: 'Cc',
            },
          },
        },
        {
          Single: {
            name: 'xfader',
            ctrl_in_sequence: [72, 73],
            midi_num: 20,
            ctrl_kind: 'EightBit',
            midi_kind: 'CoarseFine',
          },
        },
        {
          Single: {
            name: 'xfaderTouch',
            ctrl_in_num: 83,
            midi_num: 20,
            ctrl_kind: { OnOff: { mode: 'Momentary' } },
            midi_kind: 'Cc',
          },
        },
        {
          Single: {
            name: 'speedDial',
            ctrl_in_num: 74,
            ctrl_out_num: 80,
            midi_num: 10,
            ctrl_kind: { Relative: { mode: 'Raw' } },
            midi_kind: 'Cc',
          },
        },
        {
          Single: {
            name: 'speedDialButton',
            ctrl_in_num: 81,
            midi_num: 10,
            ctrl_kind: { OnOff: { mode: 'Raw' } },
            midi_kind: 'Cc',
          },
        },
      ],
    },
  },
};

export const MACOS_DOWNLOAD_URLS = {
  standalone: 'https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-STANDALONE_mac.zip',
  vst3: 'https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-VST3.zip',
  au: 'https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-AU.zip',
} as const;

export const INITIAL_PLIST_SETTINGS = {
  userName: 'auto (current macOS user)',
  basePath: '~/NOCTURN.sequencer',
  vst3Path: '~/Library/Audio/Plug-Ins/VST3',
  auPath: '~/Library/Audio/Plug-Ins/Components',
  standalonePath: '/Applications',
  binPath: '~/NOCTURN.sequencer/bin/NOCTURN.sequencer',
  stdoutPath: '~/NOCTURN.sequencer/NOCTURN.sequencer.log',
  stderrPath: '~/NOCTURN.sequencer/NOCTURN.sequencer-error.log',
  label: 'com.doerd.nocturnsequencer',
  vendorId: 4661,
  productId: 10,
  configPath: '~/NOCTURN.sequencer/config/nocturn-midi.json',
};
