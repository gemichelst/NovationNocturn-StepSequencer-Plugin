import React, { memo, useMemo, useRef, useState } from 'react';

interface RotaryEncoderProps {
  label: string;
  sublabel?: string;
  value: number; // 0-127
  touched: boolean;
  onChange: (nextValue: number, delta: number) => void;
  onTouchChange: (touched: boolean) => void;
  size?: 'md' | 'lg';
  modeLabel?: string;
  hasTouch?: boolean;
  accentColor?: 'amber' | 'cyan';
  defaultValue?: number;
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
  tooltip,
}) => {
  const dragRef = useRef<{ startY: number; startVal: number; lastSent: number } | null>(null);
  const [dragging, setDragging] = useState(false);

  const dim = size === 'lg' ? 116 : 74;
  const center = dim / 2;
  const ledRadius = size === 'lg' ? 48 : 31;
  const knobSize = size === 'lg' ? 72 : 44;

  // Precompute static LED coordinates once per size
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

  // Sweep from -135deg (bottom-left) to +135deg (bottom-right)
  const angleDeg = -135 + (value / 127) * 270;
  const activeLeds = Math.round((value / 127) * LED_COUNT);

  const handlePointerDown = (e: React.PointerEvent<HTMLButtonElement>) => {
    e.preventDefault();
    e.currentTarget.setPointerCapture(e.pointerId);
    dragRef.current = { startY: e.clientY, startVal: value, lastSent: value };
    setDragging(true);
    if (hasTouch) onTouchChange(true);
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLButtonElement>) => {
    if (!dragRef.current) return;
    const dy = dragRef.current.startY - e.clientY;
    const rawNext = Math.round(dragRef.current.startVal + dy * 0.85);
    const clamped = Math.max(0, Math.min(127, rawNext));
    if (clamped !== dragRef.current.lastSent) {
      const delta = clamped - dragRef.current.lastSent;
      dragRef.current.lastSent = clamped;
      onChange(clamped, delta);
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
    const step = e.shiftKey ? 1 : 3;
    const delta = e.deltaY < 0 ? step : -step;
    const next = Math.max(0, Math.min(127, value + delta));
    if (next !== value) {
      onChange(next, delta);
    }
  };

  const handleDoubleClick = () => {
    if (value !== defaultValue) {
      onChange(defaultValue, defaultValue - value);
    }
  };

  const activeHex = accentColor === 'cyan' ? '#22d3ee' : '#f59e0b';
  const glowClass =
    accentColor === 'cyan' ? 'ring-2 ring-cyan-400/70' : 'ring-2 ring-amber-400/70';

  return (
    <div
      className="flex flex-col items-center select-none group"
      onWheel={handleWheel}
      onDoubleClick={handleDoubleClick}
      title={tooltip ?? `Drag vertically or scroll to adjust. Double-click to reset to ${defaultValue}.`}
    >
      <div className="relative flex items-center justify-center" style={{ width: dim, height: dim }}>
        {/* Lightweight SVG LED Collar Ring (no CSS drop-shadow filters to avoid paint/audio stalls) */}
        <svg width={dim} height={dim} className="pointer-events-none">
          {ledPositions.map((pos, i) => {
            const isOn = i < activeLeds || (value > 0 && i === 0);
            return (
              <circle
                key={i}
                cx={pos.cx}
                cy={pos.cy}
                r={size === 'lg' ? 3.5 : 2.5}
                fill={isOn ? activeHex : '#27272a'}
              />
            );
          })}
        </svg>

        {/* Encoder Knob Cap */}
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
            {value}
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
