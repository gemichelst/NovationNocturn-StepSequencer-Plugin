import React, { memo, useMemo, useRef, useState } from 'react';
import type { LedRingMode } from '../types/sequencer';

interface RotaryEncoderProps {
  label: string;
  sublabel?: string;
  value: number; // 0..127 (float supported for 0.1x SHIFT fine-tune)
  touched: boolean;
  onChange: (nextValue: number, delta: number, fine?: boolean) => void;
  onTouchChange: (touched: boolean) => void;
  size?: 'md' | 'lg';
  modeLabel?: string;
  hasTouch?: boolean;
  accentColor?: 'amber' | 'cyan';
  defaultValue?: number;
  ringMode?: LedRingMode;
  tooltip?: string;
}

const LED_COUNT = 11;

const RotaryEncoderInner: React.FC<RotaryEncoderProps> = ({
  label,
  sublabel,
  value,
  touched,
  onChange,
  onTouchChange,
  size = 'md',
  modeLabel,
  hasTouch = true,
  accentColor = 'amber',
  defaultValue = 0,
  ringMode = 'minMax',
  tooltip,
}) => {
  const dragRef = useRef<{ startY: number; startVal: number; lastSent: number } | null>(null);
  const [dragging, setDragging] = useState(false);

  const dim = size === 'lg' ? 116 : 74;
  const center = dim / 2;
  const ledRadius = size === 'lg' ? 48 : 31;
  const knobSize = size === 'lg' ? 72 : 44;

  const ledPositions = useMemo(
    () =>
      Array.from({ length: LED_COUNT }).map((_, i) => {
        const deg = -135 + (i / (LED_COUNT - 1)) * 270 - 90;
        const rad = (deg * Math.PI) / 180;
        return {
          cx: center + ledRadius * Math.cos(rad),
          cy: center + ledRadius * Math.sin(rad),
        };
      }),
    [center, ledRadius]
  );

  const clampedVal = Math.max(0, Math.min(127, value));
  const angleDeg = -135 + (clampedVal / 127) * 270;
  const activeLeds = Math.round((clampedVal / 127) * LED_COUNT);
  const dotIdx = Math.max(0, Math.min(LED_COUNT - 1, Math.round((clampedVal / 127) * (LED_COUNT - 1))));
  const centerIdx = 5; // exact middle LED of 11 (0..10)

  const handlePointerDown = (e: React.PointerEvent<HTMLButtonElement>) => {
    e.preventDefault();
    e.currentTarget.setPointerCapture(e.pointerId);
    dragRef.current = { startY: e.clientY, startVal: clampedVal, lastSent: clampedVal };
    setDragging(true);
    if (hasTouch) onTouchChange(true);
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLButtonElement>) => {
    if (!dragRef.current) return;
    const fine = e.shiftKey;
    const dy = dragRef.current.startY - e.clientY;
    const sensitivity = fine ? 0.085 : 0.85; // 0.1x precision when holding SHIFT
    const rawNext = dragRef.current.startVal + dy * sensitivity;
    const next = fine
      ? Math.round(Math.max(0, Math.min(127, rawNext)) * 10) / 10
      : Math.round(Math.max(0, Math.min(127, rawNext)));
    if (Math.abs(next - dragRef.current.lastSent) >= (fine ? 0.1 : 1)) {
      const delta = next - dragRef.current.lastSent;
      dragRef.current.lastSent = next;
      onChange(next, delta, fine);
    }
  };

  const handlePointerUp = (e: React.PointerEvent<HTMLButtonElement>) => {
    if (dragRef.current) {
      try {
        e.currentTarget.releasePointerCapture(e.pointerId);
      } catch {
        // Ignore if pointer capture already released
      }
      dragRef.current = null;
    }
    setDragging(false);
    if (hasTouch) onTouchChange(false);
  };

  const handleWheel = (e: React.WheelEvent<HTMLDivElement>) => {
    e.preventDefault();
    const fine = e.shiftKey;
    const step = fine ? 0.1 : 3;
    const delta = e.deltaY < 0 ? step : -step;
    const next = fine
      ? Math.round(Math.max(0, Math.min(127, clampedVal + delta)) * 10) / 10
      : Math.round(Math.max(0, Math.min(127, clampedVal + delta)));
    if (next !== clampedVal) {
      onChange(next, delta, fine);
    }
  };

  const handleDoubleClick = () => {
    if (Math.abs(clampedVal - defaultValue) > 0.01) {
      onChange(defaultValue, defaultValue - clampedVal, false);
    }
  };

  const isLedOn = (i: number): boolean => {
    if (ringMode === 'singleDot') {
      return i === dotIdx;
    }
    if (ringMode === 'centerZero') {
      if (Math.abs(clampedVal - 64) < 0.8) return i === centerIdx;
      if (clampedVal > 64) {
        const rightSpan = Math.max(1, Math.round(((clampedVal - 64) / 63) * 5));
        return i >= centerIdx && i <= Math.min(LED_COUNT - 1, centerIdx + rightSpan);
      }
      const leftSpan = Math.max(1, Math.round(((64 - clampedVal) / 64) * 5));
      return i <= centerIdx && i >= Math.max(0, centerIdx - leftSpan);
    }
    // minMax
    return i < activeLeds || (clampedVal > 0 && i === 0);
  };

  const activeHex = accentColor === 'cyan' ? '#22d3ee' : '#f59e0b';
  const glowClass =
    accentColor === 'cyan' ? 'ring-2 ring-cyan-400/70' : 'ring-2 ring-amber-400/70';
  const displayVal =
    Math.abs(clampedVal - Math.round(clampedVal)) > 0.04
      ? clampedVal.toFixed(1)
      : String(Math.round(clampedVal));

  return (
    <div
      className="flex flex-col items-center select-none group"
      onWheel={handleWheel}
      onDoubleClick={handleDoubleClick}
      title={
        tooltip ??
        `Drag vertically or scroll to adjust. Hold SHIFT for 0.1x fine-tune. Double-click to reset to ${defaultValue}.`
      }
    >
      <div className="relative flex items-center justify-center" style={{ width: dim, height: dim }}>
        <svg width={dim} height={dim} className="pointer-events-none">
          {ledPositions.map((pos, i) => {
            const on = isLedOn(i);
            const isCenterRef = ringMode === 'centerZero' && i === centerIdx;
            return (
              <circle
                key={i}
                cx={pos.cx}
                cy={pos.cy}
                r={size === 'lg' ? 3.5 : isCenterRef ? 2.9 : 2.5}
                fill={on ? activeHex : isCenterRef ? '#52525b' : '#27272a'}
              />
            );
          })}
        </svg>

        <button
          type="button"
          onPointerDown={handlePointerDown}
          onPointerMove={handlePointerMove}
          onPointerUp={handlePointerUp}
          onPointerCancel={handlePointerUp}
          aria-label={label}
          className={`absolute rounded-full bg-gradient-to-b from-zinc-700 via-zinc-800 to-zinc-900 border border-zinc-600/80 flex items-center justify-center cursor-ns-resize ${
            touched || dragging ? glowClass : 'hover:border-zinc-400'
          }`}
          style={{ width: knobSize, height: knobSize }}
        >
          <div
            className="w-full h-full rounded-full relative flex items-start justify-center p-1.5"
            style={{ transform: `rotate(${angleDeg}deg)` }}
          >
            <span
              className={`block rounded-full ${size === 'lg' ? 'w-1.5 h-3.5' : 'w-1 h-2.5'} ${
                accentColor === 'cyan' ? 'bg-cyan-300' : 'bg-amber-400'
              }`}
            />
          </div>
          <span
            className={`absolute font-mono tabular-nums pointer-events-none ${
              size === 'lg' ? 'text-xs font-semibold text-zinc-100' : 'text-[10px] font-medium text-zinc-300'
            }`}
          >
            {displayVal}
          </span>
        </button>
      </div>

      <div className="mt-1 text-center leading-tight">
        <div className="text-[11px] font-medium text-zinc-200 flex items-center justify-center gap-1">
          <span>{label}</span>
          {touched && (
            <span
              className={`inline-block w-1.5 h-1.5 rounded-full ${
                accentColor === 'cyan' ? 'bg-cyan-400' : 'bg-amber-400'
              }`}
            />
          )}
        </div>
        {sublabel && <div className="text-[10px] font-mono text-zinc-500">{sublabel}</div>}
        {modeLabel && (
          <div className="text-[9px] font-mono uppercase tracking-wider text-zinc-500">{modeLabel}</div>
        )}
      </div>
    </div>
  );
};

export const RotaryEncoder = memo(RotaryEncoderInner);
