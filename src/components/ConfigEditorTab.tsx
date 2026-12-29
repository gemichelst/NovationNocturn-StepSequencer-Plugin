import React, { useState } from 'react';
import { Check, Download, FileCode2, RotateCcw, Terminal } from 'lucide-react';
import type { AutocrapConfig, ExpandedControl, PresetKey } from '../types/autocrap';
import { PRESET_CONFIGS } from '../data/presets';
import { downloadTextFile, generateStartupTrace } from '../utils/mappingEngine';

interface ConfigEditorTabProps {
  presetKey: PresetKey;
  configJson: string;
  configError: string | null;
  config: AutocrapConfig;
  controls: ExpandedControl[];
  onSelectPreset: (key: PresetKey) => void;
  onConfigJsonChange: (next: string) => void;
  onResetPreset: () => void;
}

export const ConfigEditorTab: React.FC<ConfigEditorTabProps> = ({
  presetKey,
  configJson,
  configError,
  config,
  controls,
  onSelectPreset,
  onConfigJsonChange,
  onResetPreset,
}) => {
  const [subView, setSubView] = useState<'mappings' | 'json' | 'trace'>('mappings');
  const startupTrace = generateStartupTrace(config, controls);

  return (
    <div className="space-y-4">
      {/* Preset Picker */}
      <div className="grid grid-cols-1 md:grid-cols-3 gap-3">
        {(Object.keys(PRESET_CONFIGS) as PresetKey[]).map((key) => {
          const item = PRESET_CONFIGS[key];
          const active = presetKey === key;
          return (
            <button
              key={key}
              type="button"
              onClick={() => onSelectPreset(key)}
              className={`text-left rounded-xl p-3.5 border transition-all ${
                active
                  ? 'bg-amber-500/10 border-amber-400/70'
                  : 'bg-zinc-900/60 border-zinc-800 hover:border-zinc-700'
              }`}
            >
              <div className="flex items-center justify-between gap-2 mb-1">
                <span className="text-sm font-semibold text-zinc-100">{item.label}</span>
                {active && <Check className="w-4 h-4 text-amber-400" />}
              </div>
              <div className="font-mono text-[11px] text-amber-300/90 mb-1.5">{item.filename}</div>
              <p className="text-xs text-zinc-400 leading-relaxed">{item.description}</p>
            </button>
          );
        })}
      </div>

      {/* Editor / Expanded Table Container */}
      <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 overflow-hidden">
        <div className="flex flex-wrap items-center justify-between gap-2 px-4 py-3 border-b border-zinc-800 bg-zinc-900">
          <div className="flex items-center gap-1 bg-zinc-950 p-1 rounded-lg border border-zinc-800">
            <button
              type="button"
              onClick={() => setSubView('mappings')}
              className={`text-xs px-3 py-1 rounded-md transition-colors ${
                subView === 'mappings'
                  ? 'bg-zinc-800 text-zinc-100 font-medium'
                  : 'text-zinc-400 hover:text-zinc-200'
              }`}
            >
              Expanded Mappings ({controls.length})
            </button>
            <button
              type="button"
              onClick={() => setSubView('json')}
              className={`text-xs px-3 py-1 rounded-md transition-colors inline-flex items-center gap-1 ${
                subView === 'json'
                  ? 'bg-zinc-800 text-zinc-100 font-medium'
                  : 'text-zinc-400 hover:text-zinc-200'
              }`}
            >
              <FileCode2 className="w-3.5 h-3.5" />
              JSON Config
            </button>
            <button
              type="button"
              onClick={() => setSubView('trace')}
              className={`text-xs px-3 py-1 rounded-md transition-colors inline-flex items-center gap-1 ${
                subView === 'trace'
                  ? 'bg-zinc-800 text-zinc-100 font-medium'
                  : 'text-zinc-400 hover:text-zinc-200'
              }`}
            >
              <Terminal className="w-3.5 h-3.5" />
              Startup Trace
            </button>
          </div>

          <div className="flex items-center gap-2">
            <button
              type="button"
              onClick={onResetPreset}
              className="inline-flex items-center gap-1 text-xs px-2.5 py-1.5 rounded-lg bg-zinc-950 hover:bg-zinc-800 text-zinc-300 border border-zinc-800"
            >
              <RotateCcw className="w-3.5 h-3.5" />
              Revert
            </button>
            <button
              type="button"
              onClick={() =>
                downloadTextFile(
                  PRESET_CONFIGS[presetKey].filename,
                  configJson,
                  'application/json;charset=utf-8'
                )
              }
              className="inline-flex items-center gap-1 text-xs px-2.5 py-1.5 rounded-lg bg-amber-500 hover:bg-amber-400 text-zinc-950 font-medium"
            >
              <Download className="w-3.5 h-3.5" />
              Download JSON
            </button>
          </div>
        </div>

        {subView === 'mappings' && (
          <div className="overflow-x-auto max-h-96 overflow-y-auto">
            <table className="w-full text-left font-mono text-xs">
              <thead className="bg-zinc-950 text-zinc-400 border-b border-zinc-800 sticky top-0">
                <tr>
                  <th className="px-4 py-2.5 font-medium">Control</th>
                  <th className="px-4 py-2.5 font-medium">Logic</th>
                  <th className="px-4 py-2.5 font-medium">Mode</th>
                  <th className="px-4 py-2.5 font-medium">USB In</th>
                  <th className="px-4 py-2.5 font-medium">USB Out</th>
                  <th className="px-4 py-2.5 font-medium">MIDI / OSC</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-zinc-800/60">
                {controls.map((ctrl) => (
                  <tr key={ctrl.id} className="hover:bg-zinc-800/40">
                    <td className="px-4 py-2 text-zinc-100">{ctrl.oscAddr}</td>
                    <td className="px-4 py-2 text-zinc-300">{ctrl.logicType}</td>
                    <td className="px-4 py-2">
                      <span
                        className={`px-1.5 py-0.5 rounded text-[10px] ${
                          ctrl.mode === 'Raw'
                            ? 'bg-rose-500/15 text-rose-300'
                            : ctrl.mode === 'Accumulate'
                              ? 'bg-amber-500/15 text-amber-300'
                              : 'bg-zinc-800 text-zinc-300'
                        }`}
                      >
                        {ctrl.mode}
                      </span>
                    </td>
                    <td className="px-4 py-2 text-zinc-400">
                      {ctrl.ctrlInSequence
                        ? `[${ctrl.ctrlInSequence.join(', ')}]`
                        : ctrl.ctrlInNum ?? '—'}
                    </td>
                    <td className="px-4 py-2 text-zinc-400">{ctrl.ctrlOutNum ?? '—'}</td>
                    <td className="px-4 py-2 text-emerald-300">
                      {ctrl.midiChannel
                        ? `Ch ${ctrl.midiChannel} ${ctrl.midiKind} ${ctrl.midiNum}`
                        : `${ctrl.midiKind} #${ctrl.midiNum ?? 0}`}
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}

        {subView === 'json' && (
          <div className="p-4 space-y-2">
            {configError && (
              <div className="text-xs px-3 py-2 rounded-lg bg-rose-500/15 border border-rose-500/40 text-rose-200 font-mono">
                Invalid JSON: {configError}
              </div>
            )}
            <textarea
              value={configJson}
              onChange={(e) => onConfigJsonChange(e.target.value)}
              spellCheck={false}
              className="w-full h-96 bg-zinc-950 border border-zinc-800 rounded-lg p-3 font-mono text-xs text-zinc-200 focus:outline-none focus:border-amber-400/60"
            />
          </div>
        )}

        {subView === 'trace' && (
          <div className="p-4 bg-zinc-950 max-h-96 overflow-y-auto font-mono text-[11px] space-y-1 text-zinc-300">
            {startupTrace.map((line, i) => (
              <div key={i} className="whitespace-pre-wrap break-all">
                {line}
              </div>
            ))}
          </div>
        )}
      </div>
    </div>
  );
};
