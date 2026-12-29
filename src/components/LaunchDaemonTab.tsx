import React, { useMemo, useState } from 'react';
import { Copy, Check, Download, FileText, Play, RotateCcw, Usb } from 'lucide-react';
import type { DaemonLogFile, PlistSettings } from '../types/autocrap';
import {
  downloadTextFile,
  formatCompactStamp,
  formatTimeStamp,
  generateLauncherScript,
  generatePlistXml,
} from '../utils/mappingEngine';

interface LaunchDaemonTabProps {
  settings: PlistSettings;
  onChange: (next: PlistSettings) => void;
}

export const LaunchDaemonTab: React.FC<LaunchDaemonTabProps> = ({ settings, onChange }) => {
  const [copiedKey, setCopiedKey] = useState<'plist' | 'script' | null>(null);
  const [logFiles, setLogFiles] = useState<DaemonLogFile[]>([]);
  const [mainLog, setMainLog] = useState<string[]>([
    'Ready. Click "Simulate USB Plug-in" to test the novationNocturn log rotation logic.',
  ]);
  const [errorLogSize, setErrorLogSize] = useState(0);

  const plistXml = useMemo(() => generatePlistXml(settings), [settings]);
  const launcherScript = useMemo(() => generateLauncherScript(settings), [settings]);

  const handleCopy = async (key: 'plist' | 'script', content: string) => {
    try {
      await navigator.clipboard.writeText(content);
      setCopiedKey(key);
      setTimeout(() => setCopiedKey(null), 1600);
    } catch {
      // Ignore clipboard failure in restricted iframes
    }
  };

  const simulateAttach = () => {
    const now = new Date();
    const stamp = formatTimeStamp(now);
    const compact = formatCompactStamp(now);
    const nextMain: string[] = [];
    let nextFiles = [...logFiles];
    let nextErrSize = errorLogSize;

    // Exact rule from original `novationNocturn` bash script: prune at >= 10 dated logs
    if (nextFiles.length >= 10) {
      nextMain.push(`${stamp}   found ${nextFiles.length} datelog files > deleting`);
      nextMain.push(`${stamp}   deleted ${nextFiles.length} datelog files`);
      nextFiles = [];
      nextErrSize = 0;
      nextMain.push(`${stamp}   reset errorlog file`);
    }

    const newFile: DaemonLogFile = {
      name: `novationNocturn-${compact}-${nextFiles.length}.log`,
      createdAt: stamp,
      sizeBytes: 0,
    };
    nextFiles.push(newFile);
    nextErrSize += 3480;
    nextMain.push(`${stamp}   created datelog file (${newFile.name})`);
    nextMain.push(`${stamp}   exec autocrap -c ${settings.configPath}`);

    setLogFiles(nextFiles);
    setErrorLogSize(nextErrSize);
    setMainLog((prev) => [...nextMain, ...prev].slice(0, 24));
  };

  const resetLogs = () => {
    setLogFiles([]);
    setErrorLogSize(0);
    setMainLog([`${formatTimeStamp()}   deleted all log files`]);
  };

  const update = <K extends keyof PlistSettings>(key: K, value: PlistSettings[K]) => {
    onChange({ ...settings, [key]: value });
  };

  return (
    <div className="space-y-4">
      <div className="grid grid-cols-1 lg:grid-cols-2 gap-4">
        {/* Form Inputs */}
        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 p-4 space-y-3">
          <div className="flex items-center gap-2 pb-2 border-b border-zinc-800">
            <Usb className="w-4 h-4 text-amber-400" />
            <h3 className="text-sm font-semibold text-zinc-100">
              macOS LaunchDaemon Generator
            </h3>
          </div>
          <p className="text-xs text-zinc-400">
            Customize the paths referenced in <span className="font-mono text-zinc-200">README.md</span>{' '}
            for automatic launch when USB device{' '}
            <span className="font-mono text-zinc-200">4661:10</span> (Novation Nocturn) attaches.
          </p>

          <div className="grid grid-cols-1 sm:grid-cols-2 gap-3 text-xs">
            <label className="space-y-1">
              <span className="text-zinc-400">macOS UserName</span>
              <input
                type="text"
                value={settings.userName}
                onChange={(e) => update('userName', e.target.value)}
                className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950 border border-zinc-800 font-mono text-zinc-100 focus:outline-none focus:border-amber-400/60"
              />
            </label>
            <label className="space-y-1">
              <span className="text-zinc-400">LaunchDaemon Label</span>
              <input
                type="text"
                value={settings.label}
                onChange={(e) => update('label', e.target.value)}
                className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950 border border-zinc-800 font-mono text-zinc-100 focus:outline-none focus:border-amber-400/60"
              />
            </label>
            <label className="space-y-1 sm:col-span-2">
              <span className="text-zinc-400">Wrapper Script Path (Program)</span>
              <input
                type="text"
                value={settings.binPath}
                onChange={(e) => update('binPath', e.target.value)}
                className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950 border border-zinc-800 font-mono text-zinc-100 focus:outline-none focus:border-amber-400/60"
              />
            </label>
            <label className="space-y-1 sm:col-span-2">
              <span className="text-zinc-400">Autocrap Config Path</span>
              <input
                type="text"
                value={settings.configPath}
                onChange={(e) => update('configPath', e.target.value)}
                className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950 border border-zinc-800 font-mono text-zinc-100 focus:outline-none focus:border-amber-400/60"
              />
            </label>
            <label className="space-y-1">
              <span className="text-zinc-400">StandardOutPath</span>
              <input
                type="text"
                value={settings.stdoutPath}
                onChange={(e) => update('stdoutPath', e.target.value)}
                className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950 border border-zinc-800 font-mono text-zinc-100 focus:outline-none focus:border-amber-400/60"
              />
            </label>
            <label className="space-y-1">
              <span className="text-zinc-400">StandardErrorPath</span>
              <input
                type="text"
                value={settings.stderrPath}
                onChange={(e) => update('stderrPath', e.target.value)}
                className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950 border border-zinc-800 font-mono text-zinc-100 focus:outline-none focus:border-amber-400/60"
              />
            </label>
          </div>
        </div>

        {/* Log Rotation Simulator */}
        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 p-4 flex flex-col gap-3">
          <div className="flex flex-wrap items-center justify-between gap-2 pb-2 border-b border-zinc-800">
            <div className="flex items-center gap-2">
              <FileText className="w-4 h-4 text-cyan-400" />
              <h3 className="text-sm font-semibold text-zinc-100">
                Log Rotation Simulator
              </h3>
            </div>
            <div className="flex items-center gap-2">
              <button
                type="button"
                onClick={simulateAttach}
                className="inline-flex items-center gap-1 text-xs font-medium px-2.5 py-1 rounded-lg bg-cyan-500 hover:bg-cyan-400 text-zinc-950"
              >
                <Play className="w-3.5 h-3.5" />
                Simulate USB Plug-in
              </button>
              <button
                type="button"
                onClick={resetLogs}
                className="inline-flex items-center gap-1 text-xs px-2 py-1 rounded-lg bg-zinc-950 hover:bg-zinc-800 text-zinc-300 border border-zinc-800"
              >
                <RotateCcw className="w-3.5 h-3.5" />
              </button>
            </div>
          </div>

          <div className="grid grid-cols-2 gap-2 text-xs font-mono">
            <div className="rounded-lg bg-zinc-950 border border-zinc-800 px-3 py-2">
              <div className="text-zinc-500 text-[10px]">DATED LOG FILES</div>
              <div className="text-zinc-100 mt-0.5">{logFiles.length} / 10 before purge</div>
            </div>
            <div className="rounded-lg bg-zinc-950 border border-zinc-800 px-3 py-2">
              <div className="text-zinc-500 text-[10px]">ERROR LOG SIZE</div>
              <div className="text-zinc-100 mt-0.5">{errorLogSize.toLocaleString()} bytes</div>
            </div>
          </div>

          <div className="flex-1 min-h-[150px] max-h-52 overflow-y-auto rounded-lg bg-zinc-950 border border-zinc-800 p-2.5 font-mono text-[11px] text-zinc-300 space-y-1">
            {mainLog.map((line, i) => (
              <div key={i} className={line.includes('deleting') || line.includes('reset') ? 'text-amber-300' : ''}>
                {line}
              </div>
            ))}
          </div>
        </div>
      </div>

      {/* Generated Plist & Script */}
      <div className="grid grid-cols-1 lg:grid-cols-2 gap-4">
        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 overflow-hidden">
          <div className="flex items-center justify-between px-4 py-2.5 border-b border-zinc-800 bg-zinc-900">
            <span className="font-mono text-xs text-zinc-200">{settings.label}.plist</span>
            <div className="flex items-center gap-2">
              <button
                type="button"
                onClick={() => handleCopy('plist', plistXml)}
                className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded bg-zinc-800 hover:bg-zinc-700 text-zinc-200"
              >
                {copiedKey === 'plist' ? <Check className="w-3.5 h-3.5 text-emerald-400" /> : <Copy className="w-3.5 h-3.5" />}
                {copiedKey === 'plist' ? 'Copied' : 'Copy'}
              </button>
              <button
                type="button"
                onClick={() => downloadTextFile(`${settings.label}.plist`, plistXml, 'application/xml')}
                className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded bg-amber-500 hover:bg-amber-400 text-zinc-950 font-medium"
              >
                <Download className="w-3.5 h-3.5" />
                Download
              </button>
            </div>
          </div>
          <pre className="p-3 bg-zinc-950 text-[11px] font-mono text-zinc-300 overflow-x-auto max-h-80">
            {plistXml}
          </pre>
        </div>

        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 overflow-hidden">
          <div className="flex items-center justify-between px-4 py-2.5 border-b border-zinc-800 bg-zinc-900">
            <span className="font-mono text-xs text-zinc-200">novationNocturn (bash wrapper)</span>
            <div className="flex items-center gap-2">
              <button
                type="button"
                onClick={() => handleCopy('script', launcherScript)}
                className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded bg-zinc-800 hover:bg-zinc-700 text-zinc-200"
              >
                {copiedKey === 'script' ? <Check className="w-3.5 h-3.5 text-emerald-400" /> : <Copy className="w-3.5 h-3.5" />}
                {copiedKey === 'script' ? 'Copied' : 'Copy'}
              </button>
              <button
                type="button"
                onClick={() => downloadTextFile('novationNocturn', launcherScript)}
                className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded bg-amber-500 hover:bg-amber-400 text-zinc-950 font-medium"
              >
                <Download className="w-3.5 h-3.5" />
                Download
              </button>
            </div>
          </div>
          <pre className="p-3 bg-zinc-950 text-[11px] font-mono text-zinc-300 overflow-x-auto max-h-80">
            {launcherScript}
          </pre>
        </div>
      </div>
    </div>
  );
};
