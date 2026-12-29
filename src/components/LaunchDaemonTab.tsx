import React, { useMemo, useState } from 'react';
import {
  Check,
  Copy,
  Download,
  FileText,
  FolderArchive,
  Lock,
  Package,
  Play,
  RotateCcw,
  Usb,
} from 'lucide-react';
import { MACOS_DOWNLOAD_URLS } from '../data/presets';
import type { DaemonLogFile, PlistSettings } from '../types/autocrap';
import {
  formatCompactStamp,
  formatTimeStamp,
  generateLauncherScript,
  generatePlistXml,
} from '../utils/mappingEngine';
import { downloadLaunchDaemonZip, downloadMacInstallerZip } from '../utils/zipBuilder';

interface LaunchDaemonTabProps {
  settings: PlistSettings;
  version: string;
}

export const LaunchDaemonTab: React.FC<LaunchDaemonTabProps> = ({ settings, version }) => {
  const [copiedKey, setCopiedKey] = useState<'plist' | 'script' | null>(null);
  const [statusMessage, setStatusMessage] = useState<string | null>(null);
  const [logFiles, setLogFiles] = useState<DaemonLogFile[]>([]);
  const [mainLog, setMainLog] = useState<string[]>([
    'Ready. Click "Simulate USB Plug-in" to test the NOCTURN.sequencer log rotation logic.',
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

  const handleDownloadBundle = () => {
    const { count, filename } = downloadLaunchDaemonZip(settings, version);
    setStatusMessage(
      `Downloaded LaunchDaemon bundle "${filename}" (${count} files with ~/NOCTURN.sequencer folder layout).`
    );
  };

  const handleDownloadInstaller = () => {
    const { count, filename } = downloadMacInstallerZip(settings, version);
    setStatusMessage(
      `Downloaded macOS Installer archive "${filename}" (${count} files — Intel & Apple Silicon launchers included).`
    );
  };

  const simulateAttach = () => {
    const now = new Date();
    const stamp = formatTimeStamp(now);
    const compact = formatCompactStamp(now);
    const nextMain: string[] = [];
    let nextFiles = [...logFiles];
    let nextErrSize = errorLogSize;

    // Exact rule from wrapper bash script: prune at >= 10 dated logs
    if (nextFiles.length >= 10) {
      nextMain.push(`${stamp}   found ${nextFiles.length} datelog files > deleting`);
      nextMain.push(`${stamp}   deleted ${nextFiles.length} datelog files`);
      nextFiles = [];
      nextErrSize = 0;
      nextMain.push(`${stamp}   reset errorlog file`);
    }

    const newFile: DaemonLogFile = {
      name: `NOCTURN.sequencer-${compact}-${nextFiles.length}.log`,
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

  const readOnlyFields: Array<{
    label: string;
    value: string;
    spanFull?: boolean;
    hint?: string;
  }> = [
    { label: 'Default Path', value: settings.basePath },
    { label: 'LaunchDaemon Label', value: settings.label },
    { label: 'Default VST3 Path', value: settings.vst3Path },
    { label: 'Default AU Path', value: settings.auPath },
    {
      label: 'Wrapper Script Path (Program)',
      value: settings.binPath,
      spanFull: true,
      hint: 'Executable bash wrapper (+x) included in both archives.',
    },
    {
      label: 'Autocrap Config Path',
      value: settings.configPath,
      spanFull: true,
      hint: 'nocturn-midi.json (default), plus nocturn-osc.json & nocturn-osc-raw.json.',
    },
    { label: 'StandardOutPath', value: settings.stdoutPath },
    { label: 'StandardErrorPath', value: settings.stderrPath },
  ];

  return (
    <div className="space-y-4">
      {statusMessage && (
        <div className="text-xs px-4 py-2.5 rounded-lg bg-zinc-900 border border-amber-400/50 text-amber-200 flex items-center justify-between gap-3">
          <span>{statusMessage}</span>
          <button
            type="button"
            onClick={() => setStatusMessage(null)}
            className="text-zinc-400 hover:text-zinc-100 shrink-0"
          >
            Dismiss
          </button>
        </div>
      )}

      <div className="grid grid-cols-1 lg:grid-cols-2 gap-4">
        {/* Locked Read-Only Default Paths */}
        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 p-4 space-y-3">
          <div className="flex flex-wrap items-center justify-between gap-2 pb-2 border-b border-zinc-800">
            <div className="flex items-center gap-2">
              <Usb className="w-4 h-4 text-amber-400" />
              <h3 className="text-sm font-semibold text-zinc-100">
                macOS LaunchDaemon Generator
              </h3>
            </div>
            <span className="inline-flex items-center gap-1 text-[11px] font-mono text-zinc-400">
              <Lock className="w-3 h-3 text-amber-400" />
              Fixed defaults
            </span>
          </div>

          <p className="text-xs text-zinc-400">
            Standard macOS paths used when USB device{' '}
            <span className="font-mono text-zinc-200">4661:10</span> (Novation Nocturn) attaches.
            These fields are locked for consistency; the macOS installer resolves{' '}
            <span className="font-mono text-zinc-200">~</span> to your real absolute home path
            (since <span className="font-mono text-zinc-200">launchd</span> does not expand{' '}
            <span className="font-mono text-zinc-200">~</span>).
          </p>

          <div className="grid grid-cols-1 sm:grid-cols-2 gap-2.5 text-xs">
            {readOnlyFields.map((field) => (
              <div
                key={field.label}
                className={`space-y-1 ${field.spanFull ? 'sm:col-span-2' : ''}`}
              >
                <span className="text-zinc-400 block">{field.label}</span>
                <input
                  type="text"
                  value={field.value}
                  readOnly
                  tabIndex={0}
                  aria-readonly="true"
                  title={field.hint ?? `${field.label} (read-only default)`}
                  className="w-full px-2.5 py-1.5 rounded-lg bg-zinc-950/90 border border-zinc-800 font-mono text-[11px] text-zinc-200 cursor-default select-all focus:outline-none focus:border-zinc-700"
                />
              </div>
            ))}
          </div>

          {/* Unified Downloads */}
          <div className="pt-3 border-t border-zinc-800 flex flex-wrap items-center gap-2.5">
            <button
              type="button"
              onClick={handleDownloadBundle}
              title={`Download NOCTURNsequencer-LaunchDaemon_v${version}.zip with folder structure, wrapper script, configs, logs, and plist template`}
              className="inline-flex items-center gap-2 px-3.5 py-2 rounded-lg bg-amber-500 hover:bg-amber-400 text-zinc-950 text-xs font-semibold transition-colors whitespace-nowrap"
            >
              <FolderArchive className="w-4 h-4" />
              Download Bundle (.zip)
            </button>

            <button
              type="button"
              onClick={handleDownloadInstaller}
              title={`Download NOVATION.sequencer.v${version}_installer.zip with separate Apple Silicon & Intel macOS installers`}
              className="inline-flex items-center gap-2 px-3.5 py-2 rounded-lg bg-zinc-800 hover:bg-zinc-700 border border-cyan-400/50 text-cyan-200 text-xs font-semibold transition-colors whitespace-nowrap"
            >
              <Package className="w-4 h-4" />
              Download macOS Installer (.zip)
            </button>
          </div>
          <div className="text-[11px] font-mono text-zinc-500 space-y-0.5">
            <div>Bundle: NOCTURNsequencer-LaunchDaemon_v{version}.zip</div>
            <div>Installer: NOVATION.sequencer.v{version}_installer.zip (Apple Silicon + Intel)</div>
          </div>
        </div>

        {/* Log Rotation Simulator + Download Sources */}
        <div className="flex flex-col gap-4">
          <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 p-4 flex flex-col gap-3 flex-1">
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
                  title="Simulate a Novation Nocturn USB plug-in event and watch log rotation"
                  className="inline-flex items-center gap-1 text-xs font-medium px-2.5 py-1 rounded-lg bg-cyan-500 hover:bg-cyan-400 text-zinc-950"
                >
                  <Play className="w-3.5 h-3.5" />
                  Simulate USB Plug-in
                </button>
                <button
                  type="button"
                  onClick={resetLogs}
                  title="Reset simulated log files"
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

            <div className="flex-1 min-h-[120px] max-h-44 overflow-y-auto rounded-lg bg-zinc-950 border border-zinc-800 p-2.5 font-mono text-[11px] text-zinc-300 space-y-1">
              {mainLog.map((line, i) => (
                <div
                  key={i}
                  className={line.includes('deleting') || line.includes('reset') ? 'text-amber-300' : ''}
                >
                  {line}
                </div>
              ))}
            </div>
          </div>

          {/* Installer Download Endpoints Reference */}
          <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 p-4 space-y-2">
            <div className="flex items-center gap-2 text-xs font-semibold text-zinc-100">
              <Download className="w-3.5 h-3.5 text-amber-400" />
              <span>macOS Installer Download Targets</span>
            </div>
            <div className="space-y-1.5 text-[11px] font-mono">
              <div className="flex flex-wrap items-center justify-between gap-2 bg-zinc-950 border border-zinc-800 rounded-lg px-2.5 py-1.5">
                <span className="text-zinc-400">Standalone → /Applications/</span>
                <a
                  href={MACOS_DOWNLOAD_URLS.standalone}
                  target="_blank"
                  rel="noopener noreferrer"
                  className="text-amber-300 hover:text-amber-200 truncate"
                >
                  NOCTURNsequencer-STANDALONE_mac.zip
                </a>
              </div>
              <div className="flex flex-wrap items-center justify-between gap-2 bg-zinc-950 border border-zinc-800 rounded-lg px-2.5 py-1.5">
                <span className="text-zinc-400">VST3 → chosen VST3 path</span>
                <a
                  href={MACOS_DOWNLOAD_URLS.vst3}
                  target="_blank"
                  rel="noopener noreferrer"
                  className="text-amber-300 hover:text-amber-200 truncate"
                >
                  NOCTURNsequencer-VST3.zip
                </a>
              </div>
              <div className="flex flex-wrap items-center justify-between gap-2 bg-zinc-950 border border-zinc-800 rounded-lg px-2.5 py-1.5">
                <span className="text-zinc-400">AU → chosen AU path</span>
                <a
                  href={MACOS_DOWNLOAD_URLS.au}
                  target="_blank"
                  rel="noopener noreferrer"
                  className="text-amber-300 hover:text-amber-200 truncate"
                >
                  NOCTURNsequencer-AU.zip
                </a>
              </div>
            </div>
          </div>
        </div>
      </div>

      {/* Generated Plist & Script Previews (Copy only — download via unified ZIP above) */}
      <div className="grid grid-cols-1 lg:grid-cols-2 gap-4">
        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 overflow-hidden">
          <div className="flex items-center justify-between px-4 py-2.5 border-b border-zinc-800 bg-zinc-900">
            <span className="font-mono text-xs text-zinc-200">
              LaunchDaemons/{settings.label}.plist
            </span>
            <button
              type="button"
              onClick={() => handleCopy('plist', plistXml)}
              title="Copy LaunchDaemon plist XML to clipboard"
              className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded bg-zinc-800 hover:bg-zinc-700 text-zinc-200"
            >
              {copiedKey === 'plist' ? (
                <Check className="w-3.5 h-3.5 text-emerald-400" />
              ) : (
                <Copy className="w-3.5 h-3.5" />
              )}
              {copiedKey === 'plist' ? 'Copied' : 'Copy'}
            </button>
          </div>
          <pre className="p-3 bg-zinc-950 text-[11px] font-mono text-zinc-300 overflow-x-auto max-h-80">
            {plistXml}
          </pre>
        </div>

        <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 overflow-hidden">
          <div className="flex items-center justify-between px-4 py-2.5 border-b border-zinc-800 bg-zinc-900">
            <span className="font-mono text-xs text-zinc-200">
              NOCTURN.sequencer/bin/NOCTURN.sequencer
            </span>
            <button
              type="button"
              onClick={() => handleCopy('script', launcherScript)}
              title="Copy bash wrapper script to clipboard"
              className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded bg-zinc-800 hover:bg-zinc-700 text-zinc-200"
            >
              {copiedKey === 'script' ? (
                <Check className="w-3.5 h-3.5 text-emerald-400" />
              ) : (
                <Copy className="w-3.5 h-3.5" />
              )}
              {copiedKey === 'script' ? 'Copied' : 'Copy'}
            </button>
          </div>
          <pre className="p-3 bg-zinc-950 text-[11px] font-mono text-zinc-300 overflow-x-auto max-h-80">
            {launcherScript}
          </pre>
        </div>
      </div>
    </div>
  );
};
