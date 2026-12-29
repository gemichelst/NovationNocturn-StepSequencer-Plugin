import React, { memo, useMemo, useState } from 'react';
import { Activity, ArrowDownLeft, ArrowUpRight, Trash2 } from 'lucide-react';
import type { SignalLogEntry } from '../types/autocrap';

interface SignalMonitorProps {
  logs: SignalLogEntry[];
  onClear: () => void;
  interfaceMode: 'Midi' | 'Osc';
}

const SignalMonitorInner: React.FC<SignalMonitorProps> = ({ logs, onClear, interfaceMode }) => {
  const [filter, setFilter] = useState<'ALL' | 'IN' | 'OUT'>('ALL');

  const filtered = useMemo(() => {
    if (filter === 'ALL') return logs;
    return logs.filter((entry) => entry.direction === filter);
  }, [logs, filter]);

  return (
    <div className="rounded-xl bg-zinc-900/70 border border-zinc-800 overflow-hidden">
      <div className="flex flex-wrap items-center justify-between gap-2 px-4 py-3 border-b border-zinc-800 bg-zinc-900">
        <div className="flex items-center gap-2">
          <Activity className="w-4 h-4 text-amber-400" />
          <h3 className="text-sm font-semibold text-zinc-100">Live Signal Monitor</h3>
          <span className="text-[11px] font-mono px-1.5 py-0.5 rounded bg-zinc-800 text-zinc-400">
            {filtered.length} events
          </span>
        </div>
        <div className="flex items-center gap-2">
          <div className="flex rounded-lg border border-zinc-800 overflow-hidden text-xs">
            {(['ALL', 'IN', 'OUT'] as const).map((item) => (
              <button
                key={item}
                type="button"
                onClick={() => setFilter(item)}
                className={`px-2.5 py-1 transition-colors ${
                  filter === item
                    ? 'bg-zinc-800 text-zinc-100 font-medium'
                    : 'bg-zinc-950 text-zinc-400 hover:text-zinc-200'
                }`}
              >
                {item}
              </button>
            ))}
          </div>
          <button
            type="button"
            onClick={onClear}
            className="inline-flex items-center gap-1 text-xs px-2.5 py-1 rounded-lg bg-zinc-950 hover:bg-zinc-800 text-zinc-400 hover:text-zinc-200 border border-zinc-800 transition-colors"
          >
            <Trash2 className="w-3.5 h-3.5" />
            Clear
          </button>
        </div>
      </div>

      <div className="max-h-72 overflow-y-auto font-mono text-xs divide-y divide-zinc-800/60">
        {filtered.length === 0 ? (
          <div className="px-4 py-8 text-center text-zinc-500">
            Move any encoder, press a button, or slide the crossfader to inspect live USB →{' '}
            {interfaceMode === 'Midi' ? 'MIDI' : 'OSC'} translations.
          </div>
        ) : (
          filtered.map((entry) => (
            <div
              key={entry.id}
              className="grid grid-cols-1 md:grid-cols-[88px_56px_124px_150px_1fr] gap-1 md:gap-3 px-4 py-2 hover:bg-zinc-800/40 items-center"
            >
              <span className="text-zinc-500 text-[11px]">{entry.timestamp}</span>
              <span
                className={`inline-flex items-center gap-1 text-[10px] font-semibold w-fit px-1.5 py-0.5 rounded ${
                  entry.direction === 'IN'
                    ? 'bg-amber-500/15 text-amber-300'
                    : 'bg-cyan-500/15 text-cyan-300'
                }`}
              >
                {entry.direction === 'IN' ? (
                  <ArrowDownLeft className="w-3 h-3" />
                ) : (
                  <ArrowUpRight className="w-3 h-3" />
                )}
                {entry.direction}
              </span>
              <span className="text-zinc-100 truncate" title={entry.oscAddr}>
                {entry.controlName}
              </span>
              <span className="text-zinc-400 text-[11px]">{entry.rawPacket}</span>
              <span className="text-emerald-300/90 text-[11px] truncate">
                {interfaceMode === 'Midi' ? entry.midiSummary : entry.oscSummary}
              </span>
            </div>
          ))
        )}
      </div>
    </div>
  );
};

export const SignalMonitor = memo(SignalMonitorInner);
