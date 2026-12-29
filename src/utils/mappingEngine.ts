import type {
  AutocrapConfig,
  CtrlKind,
  ExpandedControl,
  MappingDefinition,
  PlistSettings,
} from '../types/autocrap';

function describeCtrlKind(kind: CtrlKind): {
  logicType: ExpandedControl['logicType'];
  mode: string;
} {
  if (kind === 'EightBit') {
    return { logicType: 'EightBitLogic', mode: 'EightBit' };
  }
  if ('Relative' in kind) {
    return { logicType: 'RelativeLogic', mode: kind.Relative.mode };
  }
  return { logicType: 'OnOffLogic', mode: kind.OnOff.mode };
}

function buildExpandedControl(mapping: MappingDefinition, indexOffset: number): ExpandedControl {
  const name = mapping.name.replace('{i}', String(indexOffset));
  const { logicType, mode } = describeCtrlKind(mapping.ctrl_kind);

  const ctrlInNum = mapping.ctrl_in_num !== undefined ? mapping.ctrl_in_num + indexOffset : null;
  const ctrlOutNum = mapping.ctrl_out_num !== undefined ? mapping.ctrl_out_num + indexOffset : null;
  const ctrlInSequence = mapping.ctrl_in_sequence ? [...mapping.ctrl_in_sequence] : null;

  const midiChannel = mapping.midi ? mapping.midi.channel : null;
  const midiKind = mapping.midi ? mapping.midi.kind : mapping.midi_kind ?? 'Cc';
  const baseMidiNum = mapping.midi ? mapping.midi.num : mapping.midi_num;
  const midiNum = baseMidiNum !== undefined ? baseMidiNum + indexOffset : null;

  return {
    id: `${name}-${indexOffset}`,
    name,
    oscAddr: `/${name}`,
    logicType,
    mode,
    ctrlInNum,
    ctrlOutNum,
    ctrlInSequence,
    midiChannel,
    midiKind,
    midiNum,
  };
}

export function expandConfigMappings(config: AutocrapConfig): ExpandedControl[] {
  const result: ExpandedControl[] = [];
  for (const entry of config.mappings) {
    if ('Range' in entry) {
      const { count, mapping } = entry.Range;
      for (let i = 0; i < count; i++) {
        result.push(buildExpandedControl(mapping, i));
      }
    } else if ('Single' in entry) {
      result.push(buildExpandedControl(entry.Single, 0));
    }
  }
  return result;
}

export function formatHexByte(n: number): string {
  return `0x${(n & 0xff).toString(16).toUpperCase().padStart(2, '0')}`;
}

export function formatHexWord(n: number): string {
  return `0x${(n & 0xffff).toString(16).toUpperCase().padStart(4, '0')}`;
}

export function formatTimeStamp(date = new Date()): string {
  const pad = (v: number) => String(v).padStart(2, '0');
  return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}_${pad(date.getHours())}:${pad(date.getMinutes())}:${pad(date.getSeconds())}`;
}

export function formatCompactStamp(date = new Date()): string {
  const pad = (v: number) => String(v).padStart(2, '0');
  return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}_${pad(date.getHours())}${pad(date.getMinutes())}${pad(date.getSeconds())}`;
}

export function buildMidiBytes(channel: number, ccNum: number, value: number): [number, number, number] {
  const ch = Math.max(0, Math.min(15, channel - 1));
  const status = 0xb0 | ch;
  return [status, ccNum & 0x7f, value & 0x7f];
}

export function isMidiInterface(config: AutocrapConfig): boolean {
  return 'Midi' in config.interface;
}

export function getOscOutAddr(config: AutocrapConfig): string {
  return 'Osc' in config.interface ? config.interface.Osc.out_addr : '127.0.0.1:9901';
}

export function generatePlistXml(settings: PlistSettings): string {
  const esc = (s: string) =>
    s
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;');

  return `<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
\t<key>UserName</key>
\t<string>${esc(settings.userName)}</string>
\t<key>StandardOutPath</key>
\t<string>${esc(settings.stdoutPath)}</string>
\t<key>StandardErrorPath</key>
\t<string>${esc(settings.stderrPath)}</string>
\t<key>Label</key>
\t<string>${esc(settings.label)}</string>
\t<key>Program</key>
\t<string>${esc(settings.binPath)}</string>
\t<key>ProgramArguments</key>
\t<array>
\t\t<string>${esc(settings.binPath)}</string>
\t</array>
\t<key>LaunchEvents</key>
\t<dict>
\t\t<key>com.apple.iokit.matching</key>
\t\t<dict>
\t\t\t<key>com.apple.device-attach</key>
\t\t\t<dict>
\t\t\t\t<key>idVendor</key>
\t\t\t\t<integer>${settings.vendorId}</integer>
\t\t\t\t<key>idProduct</key>
\t\t\t\t<integer>${settings.productId}</integer>
\t\t\t\t<key>IOProviderClass</key>
\t\t\t\t<string>IOUSBDevice</string>
\t\t\t\t<key>IOMatchLaunchStream</key>
\t\t\t\t<true/>
\t\t\t</dict>
\t\t</dict>
\t</dict>
</dict>
</plist>`;
}

export function generateLauncherScript(settings: PlistSettings): string {
  return `#!/bin/bash
d=$( date '+%Y-%m-%d_%H%M%S' )
binDir="$(dirname "${settings.binPath}")"
logDir="$(dirname "${settings.stdoutPath}")"
logFile="${settings.stdoutPath}"
logFileE="${settings.stderrPath}"
logFileD="$logDir/novationNocturn-$d.log"
logFileCount=$( ls -1q "$logDir"/novationNocturn-20* 2>/dev/null | wc -l )

function logger () {
\tcurDate=$( date '+%Y-%m-%d_%H:%M:%S' )
\techo "" >> "$logFile"
\techo "$curDate   $1" >> "$logFile"
}

if [[ $logFileCount -ge 10 ]]
then
\tlogger "found $logFileCount datelog files > deleting"
\trm -f "$logDir"/novationNocturn-20*.log
\tlogger "deleted $logFileCount datelog files"
\trm -f "$logFileE"
\ttouch "$logFileE"
\tlogger "reset errorlog file"
fi

touch "$logFileD"
logger "created datelog file"

"$binDir/autocrap/autocrap" -c "${settings.configPath}"
`;
}

export function generateStartupTrace(config: AutocrapConfig, controls: ExpandedControl[]): string[] {
  const lines = [
    `[*] config loaded: vendor_id=${config.vendor_id} (${formatHexWord(config.vendor_id)}), product_id=${config.product_id} (${formatHexWord(config.product_id)})`,
    `[*] active configuration: 1`,
    `[*] manufacturer: Some("Novation DMS Ltd")`,
    `[*] product: Some("Nocturn")`,
    `[*] control in endpoint: address=${128 + config.in_endpoint} (${formatHexByte(128 + config.in_endpoint)}), Interrupt, In`,
    `[*] control out endpoint: address=${config.out_endpoint} (${formatHexByte(config.out_endpoint)}), Interrupt, Out`,
  ];

  for (const ctrl of controls) {
    if (ctrl.logicType === 'RelativeLogic') {
      lines.push(
        `[*] adding RelativeLogic { mode: ${ctrl.mode}, ctrl_in_num: ${ctrl.ctrlInNum}, ctrl_out_num: ${ctrl.ctrlOutNum ?? 'None'}, osc_addr: "${ctrl.oscAddr}" }`
      );
    } else if (ctrl.logicType === 'OnOffLogic') {
      lines.push(
        `[*] adding OnOffLogic { mode: ${ctrl.mode}, ctrl_in_num: ${ctrl.ctrlInNum}, ctrl_out_num: ${ctrl.ctrlOutNum ?? 'None'}, osc_addr: "${ctrl.oscAddr}" }`
      );
    } else {
      lines.push(
        `[*] adding EightBitLogic { ctrl_in_sequence: [${ctrl.ctrlInSequence?.join(', ') ?? ''}], osc_addr: "${ctrl.oscAddr}" }`
      );
    }
  }

  return lines;
}

export function downloadTextFile(filename: string, content: string, mime = 'text/plain;charset=utf-8'): void {
  const blob = new Blob([content], { type: mime });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  URL.revokeObjectURL(url);
}
