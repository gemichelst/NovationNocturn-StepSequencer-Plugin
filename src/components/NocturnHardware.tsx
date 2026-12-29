import React from 'react';
import { Radio, SlidersHorizontal, Zap } from 'lucide-react';
import type { ExpandedControl } from '../types/autocrap';
import { RotaryEncoder } from './RotaryEncoder';

interface NocturnHardwareProps {
  controls: ExpandedControl[];
  knobValues: number[];
  knobTouches: boolean[];
  buttonStates: boolean[];
  speedDialValue: number;
  speedDialTouched: boolean;
  speedDialButton: boolean;
  xfaderValue: number; // 0..255
  xfaderTouched: boolean;
  onKnobChange: (index: number, nextValue: number, delta: number) => void;
  onKnobTouch: (index: number, touched: boolean) => void;
  onButtonPress: (index: number, pressed: boolean) => void;
  onSpeedDialChange: (nextValue: number, delta: number) => void;
  onSpeedDialTouch: (touched: boolean) => void;
  onSpeedDialButton: (pressed: boolean) => void;
  onXfaderChange: (nextValue: number) => void;
  onXfaderTouch: (touched: boolean) => void;
  onResetAll: () => void;
  onSimulateFeedback: () => void;
  interfaceMode: 'Midi' | 'Osc';
}

export const NocturnHardware: React.FC<NocturnHardwareProps> = ({
  controls,
  knobValues,
  knobTouches,
  buttonStates,
  speedDialValue,
  speedDialTouched,
  speedDialButton,
  xfaderValue,
  xfaderTouched,
  onKnobChange,
  onKnobTouch,
  onButtonPress,
  onSpeedDialChange,
  onSpeedDialTouch,
  onSpeedDialButton,
  onXfaderChange,
  onXfaderTouch,
  onResetAll,
  onSimulateFeedback,
  interfaceMode,
}) => {
  const findCtrl = (name: string) => controls.find((c) => c.name === name);
  const knobCtrl = (i: number) => findCtrl(`knob${i}`);
  const btnCtrl = (i: number) => findCtrl(`button${i}`);
  const speedDialCtrl = findCtrl('speedDial');
  const speedDialTouchCtrl = findCtrl('speedDialTouch');
  const speedDialBtnCtrl = findCtrl('speedDialButton');
  const xfaderCtrl = findCtrl('xfader');
  const xfaderTouchCtrl = findCtrl('xfaderTouch');

  const topButtons = Array.from({ length: 8 }, (_, i) => i);
  const bottomButtons = Array.from({ length: 8 }, (_, i) => i + 8);
  const knobs = Array.from({ length: 8 }, (_, i) => i);

  const xfaderCoarse = xfaderValue >> 1; // 7-bit MSB preview
  const xfaderFine = (xfaderValue & 1) << 6;

  return (
    <div className="rounded-2xl bg-gradient-to-b from-zinc-900 to-zinc-950 border border-zinc-800 shadow-2xl p-5 md:p-6">
      {/* Chassis Top Plate */}
      <div className="flex flex-wrap items-center justify-between gap-3 pb-4 mb-5 border-b border-zinc-800/80">
        <div className="flex items-center gap-3">
          <div className="w-2.5 h-2.5 rounded-full bg-amber-400 shadow-[0_0_8px_rgba(245,158,11,0.8)]" />
          <div>
            <div className="flex items-center gap-2">
              <h2 className="text-sm font-semibold tracking-wider uppercase text-zinc-100">
                Novation Nocturn
              </h2>
              <span className="text-[11px] font-mono px-1.5 py-0.5 rounded bg-zinc-800 text-zinc-400 border border-zinc-700">
                VID 0x1235 · PID 0x000A
              </span>
            </div>
            <p className="text-xs text-zinc-400 mt-0.5">
              Drag encoders vertically, scroll to step, double-click to zero. Mode:{' '}
              <span className="font-mono text-zinc-200">{interfaceMode}</span>
            </p>
          </div>
        </div>
        <div className="flex items-center gap-2">
          <button
            type="button"
            onClick={onSimulateFeedback}
            className="inline-flex items-center gap-1.5 text-xs font-medium px-3 py-1.5 rounded-lg bg-zinc-800 hover:bg-zinc-700 text-cyan-300 border border-zinc-700 transition-colors"
            title="Simulate incoming MIDI/OSC feedback driving the LED rings and buttons"
          >
            <Zap className="w-3.5 h-3.5" />
            Test LED Feedback
          </button>
          <button
            type="button"
            onClick={onResetAll}
            className="text-xs font-medium px-3 py-1.5 rounded-lg bg-zinc-900 hover:bg-zinc-800 text-zinc-300 border border-zinc-800 transition-colors"
          >
            Reset Surface
          </button>
        </div>
      </div>

      {/* Main Hardware Layout */}
      <div className="grid grid-cols-1 xl:grid-cols-[1fr_210px] gap-6 items-center">
        {/* Left Bank: 8 Knobs + 16 Buttons + Crossfader */}
        <div className="space-y-5">
          {/* 8 Rotary Encoders */}
          <div className="grid grid-cols-4 sm:grid-cols-8 gap-3 justify-items-center bg-zinc-950/60 border border-zinc-800/70 rounded-xl p-3">
            {knobs.map((i) => {
              const ctrl = knobCtrl(i);
              const ccText =
                ctrl?.midiNum !== null && ctrl?.midiNum !== undefined
                  ? `CC ${ctrl.midiNum}`
                  : `IN ${64 + i}`;
              return (
                <RotaryEncoder
                  key={i}
                  label={`K${i + 1}`}
                  sublabel={ccText}
                  modeLabel={ctrl?.mode === 'Raw' ? 'RAW' : undefined}
                  value={knobValues[i]}
                  touched={knobTouches[i]}
                  tooltip={`K${i + 1} Encoder (${ccText}) — Drag vertically, scroll to step, or double-click to reset.`}
                  onChange={(val, delta) => onKnobChange(i, val, delta)}
                  onTouchChange={(t) => onKnobTouch(i, t)}
                />
              );
            })}
          </div>

          {/* Upper Row Buttons (button0 - button7) */}
          <div className="grid grid-cols-4 sm:grid-cols-8 gap-2">
            {topButtons.map((i) => {
              const ctrl = btnCtrl(i);
              const isOn = buttonStates[i];
              const isRaw = ctrl?.mode === 'Raw';
              return (
                <button
                  key={i}
                  type="button"
                  onPointerDown={() => onButtonPress(i, true)}
                  onPointerUp={() => {
                    if (isRaw) onButtonPress(i, false);
                  }}
                  onPointerLeave={() => {
                    if (isRaw && isOn) onButtonPress(i, false);
                  }}
                  className={`h-11 rounded-lg border flex flex-col items-center justify-center transition-all select-none ${
                    isOn
                      ? 'bg-amber-500/20 border-amber-400 text-amber-200 shadow-[0_0_12px_rgba(245,158,11,0.3)]'
                      : 'bg-zinc-900 border-zinc-700/80 text-zinc-400 hover:border-zinc-500 hover:text-zinc-200'
                  }`}
                  title={`Button B${i + 1} (CC ${ctrl?.midiNum ?? 112 + i}) — ${isRaw ? 'Momentary raw input' : 'Toggle button & LED'}.`}
                >
                  <span className="text-[11px] font-semibold">B{i + 1}</span>
                  <span className="text-[9px] font-mono opacity-80">
                    CC {ctrl?.midiNum ?? 112 + i}
                  </span>
                </button>
              );
            })}
          </div>

          {/* Lower Row Buttons (button8 - button15) */}
          <div className="grid grid-cols-4 sm:grid-cols-8 gap-2">
            {bottomButtons.map((i) => {
              const ctrl = btnCtrl(i);
              const isOn = buttonStates[i];
              const isRaw = ctrl?.mode === 'Raw';
              return (
                <button
                  key={i}
                  type="button"
                  onPointerDown={() => onButtonPress(i, true)}
                  onPointerUp={() => {
                    if (isRaw) onButtonPress(i, false);
                  }}
                  onPointerLeave={() => {
                    if (isRaw && isOn) onButtonPress(i, false);
                  }}
                  className={`h-11 rounded-lg border flex flex-col items-center justify-center transition-all select-none ${
                    isOn
                      ? 'bg-amber-500/20 border-amber-400 text-amber-200 shadow-[0_0_12px_rgba(245,158,11,0.3)]'
                      : 'bg-zinc-900 border-zinc-700/80 text-zinc-400 hover:border-zinc-500 hover:text-zinc-200'
                  }`}
                  title={`Button B${i + 1} (CC ${ctrl?.midiNum ?? 112 + i}) — ${isRaw ? 'Momentary raw input' : 'Toggle button & LED'}.`}
                >
                  <span className="text-[11px] font-semibold">B{i + 1}</span>
                  <span className="text-[9px] font-mono opacity-80">
                    CC {ctrl?.midiNum ?? 112 + i}
                  </span>
                </button>
              );
            })}
          </div>

          {/* Crossfader (8-bit, ctrl_in_sequence [72, 73]) */}
          <div className="bg-zinc-950/60 border border-zinc-800/70 rounded-xl px-4 py-3">
            <div className="flex flex-wrap items-center justify-between gap-2 mb-2">
              <div className="flex items-center gap-2 text-xs text-zinc-200 font-medium">
                <SlidersHorizontal className="w-3.5 h-3.5 text-amber-400" />
                <span>Crossfader</span>
                <span className="font-mono text-[11px] text-zinc-500">
                  seq [{xfaderCtrl?.ctrlInSequence?.join(', ') ?? '72, 73'}] ·{' '}
                  {xfaderCtrl?.midiKind ?? 'Cc'} {xfaderCtrl?.midiNum ?? 72}
                </span>
              </div>
              <div className="flex items-center gap-3 font-mono text-[11px]">
                <span className="text-zinc-400">
                  8-bit: <span className="text-zinc-100">{xfaderValue}</span>/255
                </span>
                <span className="text-zinc-500 hidden sm:inline">
                  MSB {xfaderCoarse} · LSB {xfaderFine}
                </span>
                <button
                  type="button"
                  onPointerDown={() => onXfaderTouch(true)}
                  onPointerUp={() => onXfaderTouch(false)}
                  onPointerLeave={() => {
                    if (xfaderTouched) onXfaderTouch(false);
                  }}
                  className={`px-2 py-0.5 rounded border text-[10px] transition-colors ${
                    xfaderTouched
                      ? 'border-cyan-400 bg-cyan-500/20 text-cyan-200'
                      : 'border-zinc-700 bg-zinc-900 text-zinc-400'
                  }`}
                >
                  Touch CC {xfaderTouchCtrl?.midiNum ?? 83}
                </button>
              </div>
            </div>
            <input
              type="range"
              min={0}
              max={255}
              value={xfaderValue}
              onPointerDown={() => onXfaderTouch(true)}
              onPointerUp={() => onXfaderTouch(false)}
              onChange={(e) => onXfaderChange(Number(e.target.value))}
              aria-label="Crossfader"
              className="w-full h-2.5 bg-zinc-800 rounded-lg appearance-none cursor-pointer accent-amber-400"
            />
          </div>
        </div>

        {/* Right Bank: Speed Dial */}
        <div className="bg-zinc-950/70 border border-zinc-800/80 rounded-xl p-4 flex flex-col items-center justify-between gap-4 h-full">
          <div className="flex items-center gap-1.5 text-[11px] font-mono uppercase tracking-wider text-cyan-300">
            <Radio className="w-3.5 h-3.5" />
            <span>Speed Dial</span>
          </div>

          <RotaryEncoder
            label="speedDial"
            sublabel={`IN ${speedDialCtrl?.ctrlInNum ?? 74} · OUT ${speedDialCtrl?.ctrlOutNum ?? 80}`}
            modeLabel={speedDialCtrl?.mode}
            value={speedDialValue}
            touched={speedDialTouched}
            tooltip={`Speed Dial (IN CC ${speedDialCtrl?.ctrlInNum ?? 74} / LED CC ${speedDialCtrl?.ctrlOutNum ?? 80}) — Large center encoder.`}
            onChange={onSpeedDialChange}
            onTouchChange={onSpeedDialTouch}
            size="lg"
            accentColor="cyan"
            hasTouch={Boolean(speedDialTouchCtrl)}
          />

          <div className="w-full space-y-2">
            <button
              type="button"
              onPointerDown={() => onSpeedDialButton(true)}
              onPointerUp={() => onSpeedDialButton(false)}
              onPointerLeave={() => {
                if (speedDialButton) onSpeedDialButton(false);
              }}
              className={`w-full py-2 px-3 rounded-lg border text-xs font-medium transition-all ${
                speedDialButton
                  ? 'bg-cyan-500/20 border-cyan-400 text-cyan-200 shadow-[0_0_12px_rgba(34,211,238,0.3)]'
                  : 'bg-zinc-900 border-zinc-700 text-zinc-300 hover:border-zinc-500'
              }`}
            >
              Push Button (CC {speedDialBtnCtrl?.midiNum ?? 81})
            </button>
            <div className="text-[10px] font-mono text-zinc-500 text-center">
              {speedDialTouchCtrl
                ? `Touch enabled (CC ${speedDialTouchCtrl.midiNum ?? 82})`
                : 'Touch unmapped in OSC preset'}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
};
