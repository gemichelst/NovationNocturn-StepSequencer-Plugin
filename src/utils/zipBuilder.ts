// Zero-dependency CRC32 STORE ZIP builder with Unix permission support
// for exporting /native-plugin/, LaunchDaemon bundle, and macOS installer archives.

import type { PlistSettings } from '../types/autocrap';
import {
  type ArchiveEntry,
  buildLaunchDaemonEntries,
  buildMacInstallerEntries,
} from './macInstaller';

const CRC_TABLE = (() => {
  const table = new Uint32Array(256);
  for (let i = 0; i < 256; i++) {
    let c = i;
    for (let j = 0; j < 8; j++) {
      c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    }
    table[i] = c >>> 0;
  }
  return table;
})();

function crc32(bytes: Uint8Array): number {
  let c = 0xffffffff;
  for (let i = 0; i < bytes.length; i++) {
    c = CRC_TABLE[(c ^ bytes[i]) & 0xff] ^ (c >>> 8);
  }
  return (c ^ 0xffffffff) >>> 0;
}

export function buildZipBlob(files: ArchiveEntry[]): Blob {
  const enc = new TextEncoder();
  const localParts: Uint8Array[] = [];
  const centralParts: Uint8Array[] = [];
  let offset = 0;

  for (const file of files) {
    const cleanName = file.path.replace(/^\/+/, '');
    const nameBytes = enc.encode(cleanName);
    const dataBytes = enc.encode(file.content);
    const sum = crc32(dataBytes);
    const size = dataBytes.length;

    // Unix external file attributes: preserve +x for scripts/binaries on macOS/Linux
    const unixMode = file.executable ? 0o100755 : 0o100644;
    const extAttrs = (unixMode << 16) >>> 0;

    // Local file header (30 bytes + name)
    const lh = new Uint8Array(30 + nameBytes.length);
    const lv = new DataView(lh.buffer);
    lv.setUint32(0, 0x04034b50, true);
    lv.setUint16(4, 20, true); // version needed
    lv.setUint16(6, 0, true); // flags
    lv.setUint16(8, 0, true); // method: STORE
    lv.setUint16(10, 0, true); // mod time
    lv.setUint16(12, 0x5d9d, true); // mod date
    lv.setUint32(14, sum, true);
    lv.setUint32(18, size, true);
    lv.setUint32(22, size, true);
    lv.setUint16(26, nameBytes.length, true);
    lv.setUint16(28, 0, true);
    lh.set(nameBytes, 30);

    localParts.push(lh, dataBytes);

    // Central directory header (46 bytes + name)
    const ch = new Uint8Array(46 + nameBytes.length);
    const cv = new DataView(ch.buffer);
    cv.setUint32(0, 0x02014b50, true);
    cv.setUint16(4, 0x0314, true); // version made by: Unix (3) + ZIP 2.0 (20)
    cv.setUint16(6, 20, true);
    cv.setUint16(8, 0, true);
    cv.setUint16(10, 0, true);
    cv.setUint16(12, 0, true);
    cv.setUint16(14, 0x5d9d, true);
    cv.setUint32(16, sum, true);
    cv.setUint32(20, size, true);
    cv.setUint32(24, size, true);
    cv.setUint16(28, nameBytes.length, true);
    cv.setUint16(30, 0, true);
    cv.setUint16(32, 0, true);
    cv.setUint16(34, 0, true);
    cv.setUint16(36, 0, true);
    cv.setUint32(38, extAttrs, true); // Unix permissions
    cv.setUint32(42, offset, true);
    ch.set(nameBytes, 46);

    centralParts.push(ch);
    offset += lh.length + dataBytes.length;
  }

  let cdSize = 0;
  for (const p of centralParts) cdSize += p.length;

  const eocd = new Uint8Array(22);
  const ev = new DataView(eocd.buffer);
  ev.setUint32(0, 0x06054b50, true);
  ev.setUint16(4, 0, true);
  ev.setUint16(6, 0, true);
  ev.setUint16(8, files.length, true);
  ev.setUint16(10, files.length, true);
  ev.setUint32(12, cdSize, true);
  ev.setUint32(16, offset, true);
  ev.setUint16(20, 0, true);

  return new Blob(
    [...localParts, ...centralParts, eocd] as BlobPart[],
    { type: 'application/zip' }
  );
}

function triggerZipDownload(filename: string, entries: ArchiveEntry[]): { count: number; filename: string } {
  const sorted = [...entries].sort((a, b) => a.path.localeCompare(b.path));
  const blob = buildZipBlob(sorted);
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  URL.revokeObjectURL(url);
  return { count: sorted.length, filename };
}

const nativePluginFiles = import.meta.glob<string>(
  '../../native-plugin/**/*.{h,cpp,txt,sh,ps1,md,command,json,plist}',
  { query: '?raw', import: 'default', eager: true }
);

const nativePluginWrapperFiles = import.meta.glob<string>(
  '../../native-plugin/installer/NOCTURN.sequencer/bin/NOCTURN.sequencer',
  { query: '?raw', import: 'default', eager: true }
);

export function downloadNativePluginZip(version: string): { count: number; filename: string } {
  const filename = `NOCTURNsequencer_v${version}.zip`;
  const entries: ArchiveEntry[] = [];
  const merged = { ...nativePluginFiles, ...nativePluginWrapperFiles };
  for (const [rawPath, content] of Object.entries(merged)) {
    const cleanPath = rawPath.replace(/^(\.\.\/)+/, '');
    if (typeof content === 'string') {
      const executable =
        cleanPath.endsWith('.sh') ||
        cleanPath.endsWith('.command') ||
        cleanPath.endsWith('/bin/NOCTURN.sequencer');
      entries.push({ path: cleanPath, content, executable });
    }
  }
  return triggerZipDownload(filename, entries);
}

export function downloadLaunchDaemonZip(
  settings: PlistSettings,
  version: string
): { count: number; filename: string } {
  const filename = `NOCTURNsequencer-LaunchDaemon_v${version}.zip`;
  return triggerZipDownload(filename, buildLaunchDaemonEntries(settings, version));
}

export function downloadMacInstallerZip(
  settings: PlistSettings,
  version: string
): { count: number; filename: string } {
  const filename = `NOVATION.sequencer.v${version}_installer.zip`;
  return triggerZipDownload(filename, buildMacInstallerEntries(settings, version));
}
