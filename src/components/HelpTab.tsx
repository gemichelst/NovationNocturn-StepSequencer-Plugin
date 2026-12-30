import React, { useMemo, useState } from 'react';
import { HelpCircle, Keyboard, Sliders, Usb } from 'lucide-react';
import { KNOB_ATTRIBUTES, NOCTURN_MIDI } from '../data/sequencerPresets';
import type { SampleTrack } from '../types/sequencer';
import { formatHexByte } from '../utils/mappingEngine';

interface HelpTabProps {
  tracks: SampleTrack[];
  midiOutChannel: number;
}

type HotspotId =
  | `knob-${number}`
  | `btn-${number}`
  | 'speedDial'
  | 'speedDialBtn'
  | 'xfader';

interface HotspotMeta {
  id: HotspotId;
  title: string;
  midiInfo: string;
  normalUse: string;
  shiftUse: string;
  tip: string;
}

const LED_ANGLES = Array.from({ length: 11 }, (_, i) => {
  const deg = -135 + (i / 10) * 270 - 90;
  return (deg * Math.PI) / 180;
});

const SHIFT_ROWS: Array<{ key: string; desc: string }> = [
  { key: 'B1 – B4', desc: 'Jump directly to Pages 1–4 (steps 1–64)' },
  { key: 'B5', desc: 'Toggle Speed Dial Bank 1 (9) / Bank 2 (PAN, RES, DRV, STR)' },
  { key: 'B8', desc: 'Toggle Follow Playhead auto page flip' },
  { key: 'B14 – B16', desc: 'Set selected lane length to 16 / 32 / 64 steps' },
  { key: 'Speed Dial', desc: 'Sweep lane length (16 / 32 / 64 steps)' },
  { key: 'K1 – K8', desc: 'Hold SHIFT while turning for 0.1× precision fine-tune' },
  { key: 'Tap / 2×Tap', desc: 'Tap CC 81: Play/Stop · Double-tap CC 81: Toggle Bank 1/2' },
  { key: 'Hold B1–B16', desc: 'Hold any step + turn Speed Dial/encoder to edit velocity (12–127)' },
  { key: 'Touch K1–K8', desc: 'Select & audition sample lane (when stopped)' },
];

export const HelpTab: React.FC<HelpTabProps> = ({ tracks, midiOutChannel }) => {
  const [hoveredId, setHoveredId] = useState<HotspotId | null>(null);
  const [pinnedId, setPinnedId] = useState<HotspotId>('knob-0');

  const chHex = formatHexByte(0xb0 | Math.max(0, Math.min(15, midiOutChannel - 1)));

  const hotspots = useMemo<Record<HotspotId, HotspotMeta>>(() => {
    const map = {} as Record<HotspotId, HotspotMeta>;

    for (let i = 0; i < 8; i++) {
      const trk = tracks[i];
      const name = trk?.customSampleName ?? trk?.name ?? `Track ${i + 1}`;
      map[`knob-${i}`] = {
        id: `knob-${i}`,
        title: `K${i + 1} Rotary Encoder (${name})`,
        midiInfo: `Ch ${midiOutChannel} (${chHex}) · Turn: CC ${NOCTURN_MIDI.knobInBase + i} · LED Ring: CC ${NOCTURN_MIDI.knobOutBase + i} · Touch: CC ${NOCTURN_MIDI.knobTouchBase + i}`,
        normalUse: `Adjusts the currently selected Speed Dial parameter across Bank 1 (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY) or Bank 2 (PAN, RES, DRV, STR) for lane K${i + 1} (${name}). Touching K${i + 1} selects its lane and auditions it when stopped.`,
        shiftUse: 'Hold SHIFT while turning K1–K8 for 0.1× precision fine-tuning (micro-pitch, subtle filter sweeps, pan tweaks).',
        tip: `Drag vertically or scroll (hold Shift for 0.1× fine-tune), double-click to reset (Pitch -> 0 st, Pan -> Center).`,
      };
    }

    for (let i = 0; i < 16; i++) {
      let shiftUse =
        'Hold CC 81 (Speed Dial Push) to switch to SHIFT overlay mode. Unassigned SHIFT buttons do nothing.';
      if (i < 4) {
        shiftUse = `SHIFT + B${i + 1}: Jump straight to Page ${i + 1} (steps ${i * 16 + 1}–${(i + 1) * 16}).`;
      } else if (i === 4) {
        shiftUse = 'SHIFT + B5: Toggle Speed Dial Bank 1 (9 attrs) / Bank 2 (PAN, RES, DRV, STR).';
      } else if (i === 7) {
        shiftUse =
          'SHIFT + B8: Toggle Follow Playhead (auto-flip pages as the sequence plays across 32/64 steps).';
      } else if (i === 13) {
        shiftUse = 'SHIFT + B14: Set selected lane length to 16 steps (1 bar).';
      } else if (i === 14) {
        shiftUse =
          'SHIFT + B15: Set selected lane length to 32 steps (2 bars, auto-tiles bar 1 if empty).';
      } else if (i === 15) {
        shiftUse =
          'SHIFT + B16: Set selected lane length to 64 steps (4 bars, auto-tiles if empty).';
      }

      map[`btn-${i}`] = {
        id: `btn-${i}`,
        title: `Button B${i + 1} (Step ${i + 1})`,
        midiInfo: `Ch ${midiOutChannel} (${chHex}) · Press: CC ${NOCTURN_MIDI.buttonInBase + i} · LED Out: CC ${NOCTURN_MIDI.buttonOutBase + i}`,
        normalUse: `Tap to toggle step ${i + 1} on the active page. Hold B${i + 1} and turn Speed Dial or an encoder to edit step velocity (12–127) with live Speed Dial ring feedback.`,
        shiftUse,
        tip: 'Use the Velocity lane directly below the pads or hold any step button + turn Speed Dial to shape accents.',
      };
    }

    map.speedDial = {
      id: 'speedDial',
      title: 'Speed Dial (Large Center Encoder)',
      midiInfo: `Ch ${midiOutChannel} (${chHex}) · Turn: CC ${NOCTURN_MIDI.speedDialIn} · LED Ring: CC ${NOCTURN_MIDI.speedDialOut}`,
      normalUse:
        'Selects the active attribute in Bank 1 (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY) or Bank 2 (PAN, RES, DRV, STR). Uses Single-Dot LED ring mode and pulses on beats.',
      shiftUse:
        'Hold CC 81 + Turn Speed Dial: changes the selected lane length between 16, 32, and 64 steps. While holding any step button, edits that step’s velocity.',
      tip: 'Double-tap CC 81 or press SHIFT + B5 to flip between Bank 1 and Bank 2.',
    };

    map.speedDialBtn = {
      id: 'speedDialBtn',
      title: 'Speed Dial Push Button (CC 81)',
      midiInfo: `Ch ${midiOutChannel} (${chHex}) · Push: CC ${NOCTURN_MIDI.speedDialButtonIn} · Tap / 2×Tap / Hold`,
      normalUse:
        'Quick Tap: Starts or stops playback. Double-Tap (<350 ms): Toggles Speed Dial Bank 1 / Bank 2 (PAN, RES, DRV, STR).',
      shiftUse:
        'Press & Hold: Activates SHIFT overlay (B1–B4 Pages, B5 Bank, B8 Follow, B14–B16 Length) and 0.1× fine-tune on K1–K8.',
      tip: 'You can also toggle SHIFT and Bank 1 / Bank 2 directly in the Sequencer panel.',
    };

    map.xfader = {
      id: 'xfader',
      title: 'Crossfader (8-bit High-Resolution Slider)',
      midiInfo: `Ch ${midiOutChannel} (${chHex}) · 8-bit Seq: CC [${NOCTURN_MIDI.xfaderCoarseIn}, ${NOCTURN_MIDI.xfaderFineIn}] (0–255) · Touch: CC ${NOCTURN_MIDI.xfaderTouchIn}`,
      normalUse:
        'Smoothly sweeps the selected performance target at the bottom of Sequencer: Groove Swing (0–65%), Master Volume (0–100%), or FX Return (Reverb + Delay mix).',
      shiftUse: 'Same smooth performance control while holding SHIFT.',
      tip: 'Switch the target between Swing, Master, and FX Return using the 3 buttons next to the Crossfader bar.',
    };

    return map;
  }, [tracks, midiOutChannel, chHex]);

  const activeId = hoveredId ?? pinnedId;
  const active = hotspots[activeId];

  // Layout geometry in SVG coordinate space (920 x 320)
  const knobPositions = Array.from({ length: 8 }, (_, i) => ({
    i,
    cx: 92 + i * 105,
    cy: 86,
  }));

  const leftButtons = Array.from({ length: 8 }, (_, i) => ({
    i,
    x: 42 + (i % 4) * 66,
    y: 162 + Math.floor(i / 4) * 44,
  }));

  const rightButtons = Array.from({ length: 8 }, (_, i) => ({
    i: 8 + i,
    x: 620 + (i % 4) * 66,
    y: 162 + Math.floor(i / 4) * 44,
  }));

  return (
    <div className="space-y-5">
      {/* Quick Web Hardware Notice */}
      <div className="rounded-xl bg-amber-500/10 border border-amber-400/50 p-4 flex items-start gap-3">
        <Usb className="w-5 h-5 text-amber-400 shrink-0 mt-0.5" />
        <div className="space-y-1 text-xs">
          <h2 className="text-sm font-semibold text-amber-200">
            WebMIDI &amp; Novation Nocturn Connection Guide
          </h2>
          <p className="text-zinc-200 leading-relaxed">
            Run <span className="font-mono text-amber-200">autocrap</span> (see the{' '}
            <strong className="text-zinc-100">Daemon</strong> tab for LaunchDaemon setup) so your
            Novation Nocturn exposes a virtual MIDI port, then click{' '}
            <strong className="text-zinc-100">Connect MIDI</strong> in the top bar. Avoid letting
            another app grab the same Nocturn MIDI port at the same time so LED ring feedback and
            button lights stay in sync.
          </p>
        </div>
      </div>

      {/* Interactive Hardware Outline Card */}
      <div className="rounded-2xl bg-zinc-900 border border-zinc-800 p-5 md:p-6 space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-2">
          <div>
            <h3 className="text-base font-semibold text-zinc-100 flex items-center gap-2">
              <HelpCircle className="w-4 h-4 text-amber-400" />
              Novation Nocturn Interactive Hardware Guide
            </h3>
            <p className="text-xs text-zinc-400 mt-0.5">
              Hover or click any knob, button, dial, or slider on the outline below to inspect its
              MIDI mapping and usage.
            </p>
          </div>
          <span className="text-[11px] font-mono text-zinc-500">
            Out Ch {midiOutChannel} ({chHex}) · VID 0x1235 : PID 0x000A
          </span>
        </div>

        <div className="w-full overflow-x-auto">
          <svg
            viewBox="0 0 920 320"
            className="w-full min-w-[680px] max-w-[920px] mx-auto block select-none"
            role="img"
            aria-label="Interactive Novation Nocturn controller hardware diagram"
          >
            {/* Outer chassis */}
            <rect
              x="10"
              y="10"
              width="900"
              height="300"
              rx="18"
              fill="#101014"
              stroke="#52525b"
              strokeWidth="1.5"
            />
            <rect
              x="20"
              y="20"
              width="880"
              height="280"
              rx="13"
              fill="#0a0a0d"
              stroke="#27272a"
              strokeWidth="1"
            />

            {/* Top chassis badge */}
            <circle cx="42" cy="36" r="3.5" fill="#f59e0b" />
            <text
              x="54"
              y="40"
              fill="#a1a1aa"
              fontSize="10"
              fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
              fontWeight="600"
            >
              NOVATION NOCTURN · VID 0x1235 : PID 0x000A · CH {midiOutChannel}
            </text>
            <text
              x="882"
              y="40"
              textAnchor="end"
              fill="#52525b"
              fontSize="10"
              fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
              fontWeight="600"
            >
              USB
            </text>

            {/* K1–K8 Encoders */}
            {knobPositions.map(({ i, cx, cy }) => {
              const id: HotspotId = `knob-${i}`;
              const isActive = activeId === id;
              return (
                <g
                  key={id}
                  className="cursor-pointer"
                  onMouseEnter={() => setHoveredId(id)}
                  onMouseLeave={() => setHoveredId(null)}
                  onClick={() => setPinnedId(id)}
                >
                  <title>{hotspots[id].title}</title>
                  <circle cx={cx} cy={cy} r="36" fill="transparent" />
                  {LED_ANGLES.map((rad, lIdx) => (
                    <circle
                      key={lIdx}
                      cx={cx + Math.cos(rad) * 29}
                      cy={cy + Math.sin(rad) * 29}
                      r="2.4"
                      fill={
                        isActive
                          ? '#f59e0b'
                          : lIdx <= 6
                            ? 'rgba(34, 211, 238, 0.72)'
                            : '#3f3f46'
                      }
                    />
                  ))}
                  <circle
                    cx={cx}
                    cy={cy}
                    r="21"
                    fill={isActive ? '#27272a' : '#18181b'}
                    stroke={isActive ? '#fcd34d' : '#71717a'}
                    strokeWidth={isActive ? 2 : 1.2}
                  />
                  <rect
                    x={cx - 1.5}
                    y={cy - 17}
                    width="3"
                    height="10"
                    rx="1.5"
                    fill={isActive ? '#fcd34d' : '#a1a1aa'}
                  />
                  <text
                    x={cx}
                    y={cy + 40}
                    textAnchor="middle"
                    fill={isActive ? '#fde68a' : '#e4e4e7'}
                    fontSize="10.5"
                    fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                    fontWeight="600"
                  >
                    K{i + 1}
                  </text>
                  <text
                    x={cx}
                    y={cy + 52}
                    textAnchor="middle"
                    fill="#71717a"
                    fontSize="9"
                    fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                  >
                    CC {NOCTURN_MIDI.knobInBase + i}
                  </text>
                </g>
              );
            })}

            {/* B1–B8 & B9–B16 Buttons */}
            {[...leftButtons, ...rightButtons].map(({ i, x, y }) => {
              const id: HotspotId = `btn-${i}`;
              const isActive = activeId === id;
              const isShiftKey = i < 4 || i === 4 || i === 7 || i >= 13;
              return (
                <g
                  key={id}
                  className="cursor-pointer"
                  onMouseEnter={() => setHoveredId(id)}
                  onMouseLeave={() => setHoveredId(null)}
                  onClick={() => setPinnedId(id)}
                >
                  <title>{hotspots[id].title}</title>
                  <rect
                    x={x}
                    y={y}
                    width="58"
                    height="36"
                    rx="6"
                    fill={
                      isActive
                        ? 'rgba(245, 158, 11, 0.24)'
                        : isShiftKey
                          ? '#18181b'
                          : '#0f0f12'
                    }
                    stroke={
                      isActive ? '#fcd34d' : isShiftKey ? '#52525b' : '#3f3f46'
                    }
                    strokeWidth={isActive ? 1.8 : 1.1}
                  />
                  <text
                    x={x + 29}
                    y={y + 17}
                    textAnchor="middle"
                    fill={isActive ? '#fde68a' : '#e4e4e7'}
                    fontSize="10"
                    fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                    fontWeight="600"
                  >
                    B{i + 1}
                  </text>
                  <text
                    x={x + 29}
                    y={y + 29}
                    textAnchor="middle"
                    fill="#71717a"
                    fontSize="8.5"
                    fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                  >
                    {NOCTURN_MIDI.buttonInBase + i}
                  </text>
                </g>
              );
            })}

            {/* Center Speed Dial */}
            <g
              className="cursor-pointer"
              onMouseEnter={() => setHoveredId('speedDial')}
              onMouseLeave={() => setHoveredId(null)}
              onClick={() => setPinnedId('speedDial')}
            >
              <title>{hotspots.speedDial.title}</title>
              <circle cx="460" cy="176" r="44" fill="transparent" />
              {LED_ANGLES.map((rad, lIdx) => (
                <circle
                  key={lIdx}
                  cx={460 + Math.cos(rad) * 38}
                  cy={176 + Math.sin(rad) * 38}
                  r="2.7"
                  fill={
                    activeId === 'speedDial'
                      ? '#22d3ee'
                      : lIdx % 2 === 0
                        ? 'rgba(245, 158, 11, 0.8)'
                        : '#3f3f46'
                  }
                />
              ))}
              <circle
                cx="460"
                cy="176"
                r="28"
                fill={activeId === 'speedDial' ? '#27272a' : '#18181b'}
                stroke={activeId === 'speedDial' ? '#67e8f9' : '#71717a'}
                strokeWidth={activeId === 'speedDial' ? 2 : 1.3}
              />
              <text
                x="460"
                y="173"
                textAnchor="middle"
                fill={activeId === 'speedDial' ? '#a5f3fc' : '#d4d4d8'}
                fontSize="9"
                fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                fontWeight="700"
              >
                SPEED
              </text>
              <text
                x="460"
                y="185"
                textAnchor="middle"
                fill={activeId === 'speedDial' ? '#a5f3fc' : '#d4d4d8'}
                fontSize="9"
                fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                fontWeight="700"
              >
                DIAL
              </text>
            </g>

            {/* Speed Dial Push Button (CC 81) */}
            <g
              className="cursor-pointer"
              onMouseEnter={() => setHoveredId('speedDialBtn')}
              onMouseLeave={() => setHoveredId(null)}
              onClick={() => setPinnedId('speedDialBtn')}
            >
              <title>{hotspots.speedDialBtn.title}</title>
              <rect
                x="404"
                y="218"
                width="112"
                height="24"
                rx="6"
                fill={
                  activeId === 'speedDialBtn'
                    ? 'rgba(34, 211, 238, 0.22)'
                    : '#18181b'
                }
                stroke={activeId === 'speedDialBtn' ? '#67e8f9' : '#52525b'}
                strokeWidth={activeId === 'speedDialBtn' ? 1.8 : 1.2}
              />
              <text
                x="460"
                y="233"
                textAnchor="middle"
                fill={activeId === 'speedDialBtn' ? '#a5f3fc' : '#d4d4d8'}
                fontSize="9"
                fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                fontWeight="600"
              >
                PUSH · CC {NOCTURN_MIDI.speedDialButtonIn}
              </text>
            </g>

            {/* Crossfader */}
            <g
              className="cursor-pointer"
              onMouseEnter={() => setHoveredId('xfader')}
              onMouseLeave={() => setHoveredId(null)}
              onClick={() => setPinnedId('xfader')}
            >
              <title>{hotspots.xfader.title}</title>
              <rect x="315" y="252" width="290" height="36" fill="transparent" />
              <rect
                x="328"
                y="265"
                width="264"
                height="8"
                rx="4"
                fill="#09090b"
                stroke={activeId === 'xfader' ? '#f59e0b' : '#3f3f46'}
                strokeWidth="1.2"
              />
              <rect
                x="444"
                y="256"
                width="32"
                height="26"
                rx="4"
                fill={
                  activeId === 'xfader' ? 'rgba(245, 158, 11, 0.3)' : '#27272a'
                }
                stroke={activeId === 'xfader' ? '#fcd34d' : '#a1a1aa'}
                strokeWidth="1.3"
              />
              <line
                x1="460"
                y1="260"
                x2="460"
                y2="278"
                stroke={activeId === 'xfader' ? '#fde68a' : '#e4e4e7'}
                strokeWidth="1.5"
              />
              <text
                x="460"
                y="293"
                textAnchor="middle"
                fill={activeId === 'xfader' ? '#fde68a' : '#a1a1aa'}
                fontSize="8.5"
                fontFamily="ui-monospace, SFMono-Regular, Menlo, monospace"
                fontWeight="600"
              >
                CROSSFADER · SEQ [72, 73] · TOUCH CC {NOCTURN_MIDI.xfaderTouchIn}
              </text>
            </g>
          </svg>
        </div>

        {/* Selected / Hovered Control Inspector */}
        <div className="rounded-xl bg-zinc-950 border border-amber-400/40 p-4 space-y-2">
          <div className="flex flex-wrap items-baseline justify-between gap-2">
            <h4 className="text-sm font-semibold text-amber-300">{active.title}</h4>
            <span className="text-[11px] font-mono text-cyan-300">{active.midiInfo}</span>
          </div>
          <p className="text-xs text-zinc-200 leading-relaxed">
            <strong className="text-zinc-100">Normal:</strong> {active.normalUse}
          </p>
          <p className="text-xs text-zinc-300 leading-relaxed">
            <strong className="text-cyan-300">SHIFT:</strong> {active.shiftUse}
          </p>
          <p className="text-[11px] text-zinc-500">
            <strong className="text-zinc-400">Tip:</strong> {active.tip}
          </p>
        </div>
      </div>

      {/* Three Quick-Reference Cards */}
      <div className="grid grid-cols-1 lg:grid-cols-3 gap-4">
        {/* Card 1: 9 Speed Dial Attributes */}
        <div className="rounded-xl bg-zinc-900 border border-zinc-800 p-4 space-y-3">
          <h3 className="text-sm font-semibold text-zinc-100 flex items-center gap-2">
            <Sliders className="w-4 h-4 text-amber-400" />
            Speed Dial Attributes (Bank 1 &amp; 2)
          </h3>
          <ul className="space-y-1.5 text-xs">
            {KNOB_ATTRIBUTES.map((attr) => (
              <li key={attr.key} className="flex items-start gap-2.5">
                <span
                  className={`font-mono text-[11px] font-semibold w-10 shrink-0 pt-0.5 ${
                    attr.bank === 2 ? 'text-cyan-300' : 'text-amber-300'
                  }`}
                >
                  {attr.shortLabel}
                </span>
                <span className="text-zinc-300 leading-snug">{attr.description}</span>
              </li>
            ))}
          </ul>
        </div>

        {/* Card 2: SHIFT Overlay */}
        <div className="rounded-xl bg-zinc-900 border border-zinc-800 p-4 space-y-3">
          <h3 className="text-sm font-semibold text-zinc-100 flex items-center gap-2">
            <Keyboard className="w-4 h-4 text-cyan-400" />
            SHIFT Overlay (Hold CC 81)
          </h3>
          <ul className="space-y-2.5 text-xs">
            {SHIFT_ROWS.map((row) => (
              <li key={row.key} className="flex items-start gap-2.5">
                <span className="font-mono text-[11px] font-semibold text-cyan-300 w-24 shrink-0 pt-0.5">
                  {row.key}
                </span>
                <span className="text-zinc-300 leading-snug">{row.desc}</span>
              </li>
            ))}
          </ul>
        </div>

        {/* Card 3: Web App & Hardware Quick Checklist */}
        <div className="rounded-xl bg-zinc-900 border border-zinc-800 p-4 space-y-3">
          <h3 className="text-sm font-semibold text-zinc-100 flex items-center gap-2">
            <Usb className="w-4 h-4 text-amber-400" />
            Quick Start Checklist
          </h3>
          <ol className="space-y-2.5 text-xs text-zinc-300 list-decimal list-inside leading-relaxed">
            <li>
              Run the <span className="font-mono text-zinc-100">autocrap</span> daemon (see{' '}
              <strong className="text-zinc-100">Daemon</strong> tab) to expose your Nocturn virtual
              MIDI port.
            </li>
            <li>
              Click <strong className="text-zinc-100">Connect MIDI</strong> in the top bar and pick
              your <span className="font-mono text-amber-200">autocrap</span> / Nocturn port.
            </li>
            <li>
              Press <strong className="text-zinc-100">Spacebar</strong> or tap{' '}
              <span className="font-mono text-zinc-100">CC 81</span> to start or stop the
              sequencer.
            </li>
            <li>
              Hover any knob, pad, slider, or toolbar button to view its live tooltip description.
            </li>
            <li>
              Double-click any encoder to reset it to its default value (Pitch resets to{' '}
              <span className="font-mono text-amber-200">0 st</span>).
            </li>
            <li>
              Save grooves with both a <strong className="text-zinc-100">Pattern Name</strong> and{' '}
              <strong className="text-zinc-100">Project / Track Title</strong> in your browser bank.
            </li>
          </ol>
        </div>
      </div>
    </div>
  );
};
