import React, { memo, useRef, useState } from 'react';
import {
  Copy,
  Download,
  FolderOpen,
  GripVertical,
  Play,
  RotateCcw,
  Save,
  Square,
  Trash2,
  Upload,
  Volume2,
  VolumeX,
  Zap,
} from 'lucide-react';
import {
  KNOB_ATTRIBUTES,
  KNOB_ATTRIBUTES_BANK1,
  KNOB_ATTRIBUTES_BANK2,
  NOCTURN_MIDI,
  PATTERN_PRESETS,
  STEP_LENGTHS,
  computeTracksLoopSteps,
  formatMidiNoteName,
} from '../data/sequencerPresets';
import type {
  CrossfaderTarget,
  EncoderMode,
  KnobAttribute,
  KnobBank,
  LedChaseMode,
  LedChaseSettings,
  OutputRoute,
  SampleTrack,
  SavedPattern,
  StepLength,
  TransportBackend,
} from '../types/sequencer';
import { RotaryEncoder } from './RotaryEncoder';
import { downloadTextFile, formatHexByte } from '../utils/mappingEngine';
import { createMidiClipBlob, downloadMidiClip } from '../utils/midiExport';
import { downloadLoopOptimizedWav, renderLoopOptimizedWav } from '../utils/wavExport';
import { PRESET_CONFIGS } from '../data/presets';

interface StepSequencerTabProps {
  tracks: SampleTrack[];
  selectedSample: number;
  selectedAttrIndex: number;
  activeBank: KnobBank;
  heldStep: number | null;
  activePage: number; // 0..3 (16 steps per page)
  followPlayhead: boolean;
  shiftActive: boolean;
  isPlaying: boolean;
  currentStep: number; // global step 0..63, -1 when stopped
  sweepStep: number; // -1 idle, 0..15 during Test LED Sweep
  bpm: number;
  swing: number;
  xfaderValue: number; // 0..255
  xfaderTarget: CrossfaderTarget;
  presetId: string;
  chaseSettings: LedChaseSettings;
  savedPatterns: SavedPattern[];
  hasMidiOutput: boolean;
  detectedMidiInfo: string | null;
  speedDialTouched: boolean;
  speedDialButton: boolean;
  onTogglePlay: () => void;
  onSelectSample: (index: number, triggerSound?: boolean) => void;
  onSelectAttrIndex: (index: number) => void;
  onSelectBank: (bank: KnobBank) => void;
  onToggleBank: () => void;
  onStepHoldStart: (globalStepIdx: number) => void;
  onStepHoldEnd: () => boolean;
  onSetTrackMidiNote: (trackIndex: number, note: number) => void;
  onSetTrackOutputRoute: (trackIndex: number, route: OutputRoute) => void;
  onSelectPage: (page: number) => void;
  onSetTrackLength: (trackIndex: number, length: StepLength) => void;
  onSetAllTracksLength: (length: StepLength) => void;
  onCopyPageToNext: (trackIndex: number, page: number) => void;
  onToggleFollowPlayhead: () => void;
  onToggleShift: () => void;
  onKnobParamChange: (trackIndex: number, attr: KnobAttribute, value: number, delta: number, fine?: boolean) => void;
  onKnobTouchChange: (trackIndex: number, touched: boolean) => void;
  onToggleStep: (trackIndex: number, stepIndex: number) => void;
  onVelocityChange: (trackIndex: number, stepIndex: number, velocity: number) => void;
  onToggleMute: (trackIndex: number) => void;
  onClearTrack: (trackIndex: number) => void;
  onLoadSampleFile: (trackIndex: number, file: File) => void;
  onResetSampleFile: (trackIndex: number) => void;
  onBpmChange: (bpm: number) => void;
  onSwingChange: (swing: number) => void;
  onXfaderChange: (value: number) => void;
  onXfaderTargetChange: (target: CrossfaderTarget) => void;
  onSelectPreset: (presetId: string) => void;
  onChaseSettingsChange: (next: LedChaseSettings) => void;
  onSyncAllLeds: () => void;
  onTestLedSweep: () => void;
  onSavePattern: (name: string, projectTitle: string) => void;
  onLoadSavedPattern: (id: string) => void;
  onDeleteSavedPattern: (id: string) => void;
  onImportPatterns: (file: File) => void;
  onSpeedDialChange: (nextValue: number, delta: number) => void;
  onSpeedDialTouch: (touched: boolean) => void;
  onSpeedDialButton: (pressed: boolean) => void;
  onAuditionSample: (trackIndex: number) => void;
  onNotice?: (msg: string) => void;
}

const BEAT_GROUPS = [
  [0, 1, 2, 3],
  [4, 5, 6, 7],
  [8, 9, 10, 11],
  [12, 13, 14, 15],
];

const CHASE_MODES: Array<{ id: LedChaseMode; label: string }> = [
  { id: 'glowTrail', label: 'Smooth Trail (Comet)' },
  { id: 'pulseOn', label: 'Running Light (Pulse On)' },
  { id: 'invert', label: 'TR Invert' },
  { id: 'offOnly', label: 'Empty Steps Only' },
  { id: 'off', label: 'Off' },
];

const lengthToDialVal = (len: StepLength): number => (len === 16 ? 0 : len === 32 ? 64 : 127);

const StepSequencerTabInner: React.FC<StepSequencerTabProps> = ({
  tracks,
  selectedSample,
  selectedAttrIndex,
  activeBank,
  heldStep,
  activePage,
  followPlayhead,
  shiftActive,
  isPlaying,
  currentStep,
  sweepStep,
  bpm,
  swing,
  xfaderValue,
  xfaderTarget,
  presetId,
  chaseSettings,
  savedPatterns,
  hasMidiOutput,
  detectedMidiInfo,
  speedDialTouched,
  speedDialButton,
  onTogglePlay,
  onSelectSample,
  onSelectAttrIndex,
  onSelectBank,
  onToggleBank,
  onStepHoldStart,
  onStepHoldEnd,
  onSetTrackMidiNote,
  onSetTrackOutputRoute,
  onSelectPage,
  onSetTrackLength,
  onSetAllTracksLength,
  onCopyPageToNext,
  onToggleFollowPlayhead,
  onToggleShift,
  onKnobParamChange,
  onKnobTouchChange,
  onToggleStep,
  onVelocityChange,
  onToggleMute,
  onClearTrack,
  onLoadSampleFile,
  onResetSampleFile,
  onBpmChange,
  onSwingChange,
  onXfaderChange,
  onXfaderTargetChange,
  onSelectPreset,
  onChaseSettingsChange,
  onSyncAllLeds,
  onTestLedSweep,
  onSavePattern,
  onLoadSavedPattern,
  onDeleteSavedPattern,
  onImportPatterns,
  onSpeedDialChange,
  onSpeedDialTouch,
  onSpeedDialButton,
  onAuditionSample,
  onNotice,
}) => {
  const fileInputsRef = useRef<(HTMLInputElement | null)[]>([]);
  const importInputRef = useRef<HTMLInputElement | null>(null);
  const [showVelocityLane, setShowVelocityLane] = useState<boolean>(true);
  const [matrixView, setMatrixView] = useState<'page' | 'all'>('page');
  const [patternName, setPatternName] = useState<string>('');
  const [projectTitle, setProjectTitle] = useState<string>('');
  const [draggingVelStep, setDraggingVelStep] = useState<number | null>(null);
  const [wavStemIndex, setWavStemIndex] = useState<number>(-1); // -1 = Master
  const [renderingWav, setRenderingWav] = useState<boolean>(false);
  const lastWavCacheRef = useRef<{ url: string; filename: string } | null>(null);
  const stepPressHandledRef = useRef<boolean>(false);

  const activeTrack = tracks[selectedSample];
  const activeAttr = KNOB_ATTRIBUTES[selectedAttrIndex];
  const bankAttrs = activeBank === 2 ? KNOB_ATTRIBUTES_BANK2 : KNOB_ATTRIBUTES_BANK1;
  const posInBank = Math.max(0, bankAttrs.findIndex((a) => a.key === activeAttr.key));
  const pageOffset = activePage * 16;
  const maxPagesForActive = activeTrack.stepLength / 16; // 1, 2, or 4
  const maxLoopLength = Math.max(...tracks.map((t) => t.stepLength)) as StepLength;
  const lcmLoopSteps = computeTracksLoopSteps(tracks);

  // Compute active track's local step within its own loop length
  const activeTrackStep = isPlaying && currentStep >= 0 ? currentStep % activeTrack.stepLength : -1;
  const activeTrackPlayingPage = activeTrackStep >= 0 ? Math.floor(activeTrackStep / 16) : -1;
  const visibleLocalPlayhead =
    sweepStep >= 0
      ? sweepStep
      : activeTrackStep >= pageOffset && activeTrackStep < pageOffset + 16
        ? activeTrackStep - pageOffset
        : -1;
  const prevLocalPlayhead =
    chaseSettings.mode === 'glowTrail' && visibleLocalPlayhead >= 0
      ? visibleLocalPlayhead === 0
        ? sweepStep >= 0
          ? -1
          : 15
        : visibleLocalPlayhead - 1
      : -1;

  // Dynamic BPM-synced pulse timing for compositor-only animations
  const sixteenthMs = Math.round((60 / Math.max(40, bpm) / 4) * 1000);
  const pulseMs = Math.max(115, Math.min(340, Math.round(sixteenthMs * 0.95)));
  const haloMs = Math.max(
    180,
    Math.min(540, Math.round(sixteenthMs * (chaseSettings.mode === 'glowTrail' ? 1.85 : 1.35)))
  );
  const isQuarterBeat = isPlaying && currentStep >= 0 && currentStep % 4 === 0;
  const isDownbeat = isPlaying && currentStep >= 0 && currentStep % 16 === 0;
  const animStyle = {
    '--step-pulse-ms': `${pulseMs}ms`,
    '--step-halo-ms': `${haloMs}ms`,
  } as React.CSSProperties;

  const speedDialDisplayVal =
    heldStep !== null
      ? activeTrack.velocities[heldStep] ?? 96
      : shiftActive
        ? lengthToDialVal(activeTrack.stepLength)
        : bankAttrs.length > 1
          ? Math.round((posInBank / (bankAttrs.length - 1)) * 127)
          : 0;

  const outStatusHex = formatHexByte(0xb0 | Math.max(0, Math.min(15, chaseSettings.midiOutChannel - 1)));

  const handleDragMidiStart = (e: React.DragEvent<HTMLButtonElement>) => {
    const filename = `NOCTURN_${Math.round(bpm)}BPM_${lcmLoopSteps}st.mid`;
    const blob = createMidiClipBlob(tracks, bpm, swing, {
      globalChannel: chaseSettings.midiNoteGlobalChannel,
      perLaneChannels: chaseSettings.midiNotePerLaneChannels,
    });
    const url = URL.createObjectURL(blob);
    e.dataTransfer.setData('DownloadURL', `audio/midi:${filename}:${url}`);
    e.dataTransfer.effectAllowed = 'copy';
    window.setTimeout(() => URL.revokeObjectURL(url), 10000);
  };

  const handleExportMidiClick = () => {
    const filename = `NOCTURN_${Math.round(bpm)}BPM_${lcmLoopSteps}st.mid`;
    downloadMidiClip(tracks, bpm, swing, filename, {
      globalChannel: chaseSettings.midiNoteGlobalChannel,
      perLaneChannels: chaseSettings.midiNotePerLaneChannels,
    });
    onNotice?.(`Exported MIDI clip "${filename}" (${lcmLoopSteps} steps LCM).`);
  };

  const handleExportWavClick = async () => {
    if (renderingWav) return;
    setRenderingWav(true);
    try {
      const stemTrackIndex = wavStemIndex >= 0 ? wavStemIndex : null;
      const result = await renderLoopOptimizedWav(tracks, bpm, swing, { stemTrackIndex });
      if (lastWavCacheRef.current) URL.revokeObjectURL(lastWavCacheRef.current.url);
      const url = URL.createObjectURL(result.blob);
      lastWavCacheRef.current = { url, filename: result.filename };
      await downloadLoopOptimizedWav(tracks, bpm, swing, { stemTrackIndex });
      onNotice?.(`Rendered 2-pass loop-optimized WAV "${result.filename}" (${result.loopSteps} steps).`);
    } catch {
      onNotice?.('Failed to render loop-optimized WAV stem.');
    } finally {
      setRenderingWav(false);
    }
  };

  const handleDragWavStart = (e: React.DragEvent<HTMLButtonElement>) => {
    if (lastWavCacheRef.current) {
      e.dataTransfer.setData(
        'DownloadURL',
        `audio/wav:${lastWavCacheRef.current.filename}:${lastWavCacheRef.current.url}`
      );
      e.dataTransfer.effectAllowed = 'copy';
    }
  };

  const exportSequencerConfig = () => {
    const base = PRESET_CONFIGS['nocturn-midi'].config;
    downloadTextFile(
      'nocturn-sequencer-midi.json',
      JSON.stringify(base, null, 2),
      'application/json;charset=utf-8'
    );
  };

  const exportSavedPatterns = () => {
    downloadTextFile(
      'nocturn-saved-patterns.json',
      JSON.stringify(savedPatterns, null, 2),
      'application/json;charset=utf-8'
    );
  };

  const handleSaveSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    const trimmed = patternName.trim();
    const trimmedProject = projectTitle.trim();
    const fallbackName = `Pattern ${savedPatterns.length + 1} (${bpm} BPM)`;
    onSavePattern(trimmed || fallbackName, trimmedProject);
    setPatternName('');
    setProjectTitle('');
  };

  const updateVelocityFromPointer = (globalStepIdx: number, e: React.PointerEvent<HTMLDivElement>) => {
    const rect = e.currentTarget.getBoundingClientRect();
    const ratio = 1 - (e.clientY - rect.top) / rect.height;
    const clamped = Math.max(12, Math.min(127, Math.round(ratio * 127)));
    onVelocityChange(selectedSample, globalStepIdx, clamped);
  };

  const handleShiftButtonPress = (btnIdx: number) => {
    if (btnIdx >= 0 && btnIdx < 4) {
      if (btnIdx < maxPagesForActive) onSelectPage(btnIdx);
      return;
    }
    if (btnIdx === 4) {
      onToggleBank();
      return;
    }
    if (btnIdx === 7) {
      onToggleFollowPlayhead();
      return;
    }
    if (btnIdx === 13) onSetTrackLength(selectedSample, 16);
    if (btnIdx === 14) onSetTrackLength(selectedSample, 32);
    if (btnIdx === 15) onSetTrackLength(selectedSample, 64);
  };

  return (
    <div className="space-y-5" style={animStyle}>
      {/* Transport & Pattern Bar */}
      <div className="rounded-xl bg-zinc-900 border border-zinc-800 p-4 flex flex-wrap items-center justify-between gap-4">
        <div className="flex flex-wrap items-center gap-3">
          <button
            type="button"
            onClick={onTogglePlay}
            title={isPlaying ? 'Stop step sequencer playback (Spacebar or Tap CC 81)' : 'Start step sequencer playback (Spacebar or Tap CC 81)'}
            className={`inline-flex items-center gap-2 px-5 py-2.5 rounded-lg text-sm font-semibold transition-colors whitespace-nowrap shrink-0 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-amber-400 ${
              isPlaying
                ? 'bg-rose-500 hover:bg-rose-400 text-zinc-950'
                : 'bg-amber-500 hover:bg-amber-400 text-zinc-950'
            }`}
          >
            {isPlaying ? <Square className="w-4 h-4 fill-current" /> : <Play className="w-4 h-4 fill-current" />}
            {isPlaying ? 'Stop' : 'Play'}
          </button>

          <div
            key={isQuarterBeat ? `beat-${currentStep}` : 'idle-step'}
            title={`Current step inside selected lane K${activeTrack.index + 1} (${activeTrack.stepLength} steps total)`}
            className={`px-3 py-1.5 rounded-lg bg-zinc-950 border font-mono tabular-nums text-sm whitespace-nowrap shrink-0 transition-colors ${
              isDownbeat
                ? 'border-amber-300 text-amber-200 pad-glow-armed seq-beat-pulse'
                : isQuarterBeat
                  ? 'border-amber-400/60 text-zinc-100 seq-beat-pulse'
                  : 'border-zinc-800 text-zinc-100'
            }`}
          >
            Step {activeTrackStep >= 0 ? String(activeTrackStep + 1).padStart(2, '0') : '--'} / {activeTrack.stepLength}
          </div>

          <label className="flex items-center gap-2 text-xs text-zinc-300 whitespace-nowrap shrink-0" title="Sequencer tempo (60–200 BPM)">
            <span>BPM</span>
            <input
              type="range"
              min={60}
              max={200}
              value={bpm}
              onChange={(e) => onBpmChange(Number(e.target.value))}
              aria-label="Tempo BPM"
              className="w-24 accent-amber-400 cursor-pointer"
            />
            <span className="font-mono tabular-nums text-zinc-100 w-8 text-right">{bpm}</span>
          </label>

          <label className="flex items-center gap-2 text-xs text-zinc-300 whitespace-nowrap shrink-0" title="Groove swing delay applied to odd 16th-note steps (0–65%)">
            <span>Swing</span>
            <input
              type="range"
              min={0}
              max={65}
              value={swing}
              onChange={(e) => onSwingChange(Number(e.target.value))}
              aria-label="Swing percentage"
              className="w-20 accent-amber-400 cursor-pointer"
            />
            <span className="font-mono tabular-nums text-zinc-100 w-9 text-right">{swing}%</span>
          </label>
        </div>

        <div className="flex flex-wrap items-center gap-2">
          <button
            type="button"
            draggable
            onDragStart={handleDragMidiStart}
            onClick={handleExportMidiClick}
            title={`Drag into your DAW or click to download single-track MIDI clip (${lcmLoopSteps} steps LCM)`}
            className="inline-flex items-center gap-1 text-xs font-semibold px-3 py-2 rounded-lg bg-cyan-500/15 hover:bg-cyan-500/25 text-cyan-200 border border-cyan-400/50 transition-colors whitespace-nowrap shrink-0 cursor-grab active:cursor-grabbing"
          >
            <GripVertical className="w-3.5 h-3.5" />
            DRAG MIDI
          </button>

          <div className="inline-flex items-center rounded-lg border border-amber-400/40 bg-zinc-950 overflow-hidden shrink-0">
            <select
              value={wavStemIndex}
              onChange={(e) => setWavStemIndex(Number(e.target.value))}
              aria-label="WAV export stem"
              title="Choose Master mix or individual lane stem for 2-pass loop-optimized WAV render"
              className="text-xs font-mono bg-zinc-950 text-zinc-200 px-2 py-2 border-r border-zinc-800 focus:outline-none"
            >
              <option value={-1}>Master</option>
              {tracks.map((t) => (
                <option key={t.index} value={t.index}>
                  K{t.index + 1}
                </option>
              ))}
            </select>
            <button
              type="button"
              draggable={Boolean(lastWavCacheRef.current)}
              onDragStart={handleDragWavStart}
              onClick={handleExportWavClick}
              disabled={renderingWav}
              title="Render 2-pass seamless loop-optimized WAV (warms reverb/delay in pass 1, extracts pass 2)"
              className="inline-flex items-center gap-1 text-xs font-semibold px-3 py-2 bg-amber-500/15 hover:bg-amber-500/25 text-amber-200 disabled:opacity-50 transition-colors whitespace-nowrap cursor-grab active:cursor-grabbing"
            >
              <GripVertical className="w-3.5 h-3.5" />
              {renderingWav ? 'Rendering…' : 'DRAG WAV'}
            </button>
          </div>

          <select
            value={presetId}
            onChange={(e) => onSelectPreset(e.target.value)}
            aria-label="Starter drum pattern"
            className="text-xs font-medium bg-zinc-950 border border-zinc-700 rounded-lg px-3 py-2 text-zinc-200 focus:outline-none focus:border-amber-400"
          >
            {PATTERN_PRESETS.map((p) => (
              <option key={p.id} value={p.id}>
                Preset: {p.name}
              </option>
            ))}
          </select>

          <button
            type="button"
            onClick={exportSequencerConfig}
            className="inline-flex items-center gap-1.5 text-xs font-medium px-3 py-2 rounded-lg bg-zinc-950 hover:bg-zinc-800 text-zinc-200 border border-zinc-800 transition-colors whitespace-nowrap shrink-0"
          >
            <Download className="w-3.5 h-3.5" />
            MIDI Config
          </button>
        </div>
      </div>

      {/* Saved Pattern Bank (localStorage + Export/Import) */}
      <div className="rounded-xl bg-zinc-900 border border-zinc-800 p-4 space-y-3">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div className="space-y-0.5">
            <h3 className="text-sm font-semibold text-zinc-100">Saved Patterns</h3>
            <p className="text-xs text-zinc-400">
              Saves all 8 tracks (16/32/64 step lengths, steps, velocities, ADSR/FX settings), BPM, and swing locally in your browser.
            </p>
          </div>

          <div className="flex flex-wrap items-center gap-2">
            <form onSubmit={handleSaveSubmit} className="flex flex-wrap items-center gap-2">
              <input
                type="text"
                value={patternName}
                onChange={(e) => setPatternName(e.target.value)}
                placeholder="Pattern name..."
                aria-label="Pattern name"
                title="Name for the saved drum pattern"
                className="w-36 sm:w-40 px-3 py-1.5 rounded-lg bg-zinc-950 border border-zinc-700 text-xs text-zinc-100 placeholder:text-zinc-500 focus:outline-none focus:border-amber-400"
              />
              <input
                type="text"
                value={projectTitle}
                onChange={(e) => setProjectTitle(e.target.value)}
                placeholder="Project / track title..."
                aria-label="Project or track title"
                title="Optional project or track title you were working on when saving this pattern"
                className="w-40 sm:w-48 px-3 py-1.5 rounded-lg bg-zinc-950 border border-zinc-700 text-xs text-zinc-100 placeholder:text-zinc-500 focus:outline-none focus:border-amber-400"
              />
              <button
                type="submit"
                title="Save all 8 tracks, pitch, ADSR/FX, BPM, and swing locally in your browser"
                className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg bg-amber-500 hover:bg-amber-400 text-zinc-950 text-xs font-semibold whitespace-nowrap shrink-0"
              >
                <Save className="w-3.5 h-3.5" />
                Save Pattern
              </button>
            </form>

            <button
              type="button"
              onClick={exportSavedPatterns}
              disabled={savedPatterns.length === 0}
              className="inline-flex items-center gap-1.5 px-2.5 py-1.5 rounded-lg bg-zinc-950 hover:bg-zinc-800 disabled:opacity-40 text-zinc-300 border border-zinc-800 text-xs whitespace-nowrap shrink-0"
              title="Export saved pattern bank as JSON"
            >
              <Download className="w-3.5 h-3.5" />
              Export
            </button>

            <button
              type="button"
              onClick={() => importInputRef.current?.click()}
              className="inline-flex items-center gap-1.5 px-2.5 py-1.5 rounded-lg bg-zinc-950 hover:bg-zinc-800 text-zinc-300 border border-zinc-800 text-xs whitespace-nowrap shrink-0"
              title="Import pattern bank JSON"
            >
              <Upload className="w-3.5 h-3.5" />
              Import
            </button>
            <input
              ref={importInputRef}
              type="file"
              accept="application/json,.json"
              className="hidden"
              onChange={(e) => {
                const file = e.target.files?.[0];
                if (file) onImportPatterns(file);
                e.target.value = '';
              }}
            />
          </div>
        </div>

        {savedPatterns.length === 0 ? (
          <div className="text-xs text-zinc-500 pt-1">
            No custom patterns saved yet. Enter a pattern name and optional project/track title above, then click Save Pattern.
          </div>
        ) : (
          <div className="flex flex-wrap gap-2 pt-1">
            {savedPatterns.map((pat) => (
              <div
                key={pat.id}
                className="flex items-center gap-2 rounded-lg bg-zinc-950 border border-zinc-800 px-3 py-1.5 text-xs"
              >
                <button
                  type="button"
                  onClick={() => onLoadSavedPattern(pat.id)}
                  className="inline-flex items-center gap-1.5 text-zinc-100 hover:text-amber-300 font-medium whitespace-nowrap"
                  title={
                    pat.projectTitle
                      ? `Load "${pat.name}" · Project: ${pat.projectTitle} (${pat.bpm} BPM, ${pat.swing}% swing)`
                      : `Load "${pat.name}" (${pat.bpm} BPM, ${pat.swing}% swing)`
                  }
                >
                  <FolderOpen className="w-3.5 h-3.5 text-amber-400" />
                  <span>{pat.name}</span>
                  {pat.projectTitle && (
                    <span className="text-[11px] font-normal text-amber-300/80">
                      · {pat.projectTitle}
                    </span>
                  )}
                </button>
                <span className="font-mono tabular-nums text-[11px] text-zinc-500">
                  {pat.bpm} BPM
                </span>
                <button
                  type="button"
                  onClick={() => onDeleteSavedPattern(pat.id)}
                  aria-label={`Delete pattern ${pat.name}`}
                  title={`Delete saved pattern "${pat.name}"`}
                  className="text-zinc-500 hover:text-rose-400 transition-colors"
                >
                  <Trash2 className="w-3.5 h-3.5" />
                </button>
              </div>
            ))}
          </div>
        )}
      </div>

      {/* Main Hardware Surface: Speed Dial (with SHIFT) + 8 Sample Knobs + 16 Steps + Velocity */}
      <div className="rounded-2xl bg-zinc-900 border border-zinc-800 p-5 md:p-6 space-y-6">
        {/* Selected Sample + Speed Dial Attribute Header */}
        <div className="flex flex-wrap items-end justify-between gap-4 pb-4 border-b border-zinc-800">
          <div className="space-y-1">
            <div className="text-xs text-zinc-400">
              MIDI Out Ch {chaseSettings.midiOutChannel} ({outStatusHex})
              {detectedMidiInfo ? ` · Last hardware input: ${detectedMidiInfo}` : ''}
            </div>
            <div className="flex flex-wrap items-baseline gap-3">
              <h2 className="text-xl font-semibold text-zinc-100 tracking-tight">
                K{activeTrack.index + 1} · {activeTrack.customSampleName ?? activeTrack.name}
              </h2>
              <span className="text-sm font-mono tabular-nums text-amber-400">
                {heldStep !== null
                  ? `Editing Step ${heldStep + 1} Velocity: ${activeTrack.velocities[heldStep] ?? 96}`
                  : shiftActive
                    ? `SHIFT · Length ${activeTrack.stepLength} steps · Fine-Tune 0.1×`
                    : `${activeAttr.label}: ${activeAttr.formatValue(activeTrack.params[activeAttr.key])}`}
              </span>
            </div>
          </div>

          <div className="flex flex-wrap items-center gap-2">
            <button
              type="button"
              onClick={onSyncAllLeds}
              className="text-xs font-medium px-3 py-1.5 rounded-lg bg-zinc-800 hover:bg-zinc-700 text-zinc-200 transition-colors whitespace-nowrap shrink-0"
              title="Clear all 16 Nocturn button LEDs, then light active page steps + sync knob rings"
            >
              Sync LEDs
            </button>
            <button
              type="button"
              onClick={() => onAuditionSample(selectedSample)}
              className="text-xs font-medium px-3 py-1.5 rounded-lg bg-zinc-800 hover:bg-zinc-700 text-zinc-200 transition-colors whitespace-nowrap shrink-0"
            >
              Trigger Hit
            </button>
            <button
              type="button"
              onClick={() => onClearTrack(selectedSample)}
              className="inline-flex items-center gap-1.5 text-xs font-medium px-3 py-1.5 rounded-lg bg-zinc-950 hover:bg-zinc-800 text-zinc-300 border border-zinc-800 transition-colors whitespace-nowrap shrink-0"
            >
              <Trash2 className="w-3.5 h-3.5" />
              Clear Lane
            </button>
          </div>
        </div>

        {/* Speed Dial Bank 1 (9) / Bank 2 (4: PAN, RES, DRV, STR) Attribute Bar */}
        <div className="space-y-2">
          <div className="flex flex-wrap items-center justify-between gap-2 text-xs text-zinc-400">
            <div className="flex flex-wrap items-center gap-2">
              <div className="inline-flex items-center rounded-lg bg-zinc-950 border border-zinc-800 p-0.5">
                <button
                  type="button"
                  onClick={() => onSelectBank(1)}
                  title="Primary Bank 1: VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY (double-tap CC 81 or SHIFT+B5)"
                  className={`px-2.5 py-1 rounded-md text-[11px] font-semibold transition-colors whitespace-nowrap ${
                    activeBank === 1
                      ? 'bg-amber-500 text-zinc-950'
                      : 'text-zinc-400 hover:text-zinc-100'
                  }`}
                >
                  Bank 1 (9)
                </button>
                <button
                  type="button"
                  onClick={() => onSelectBank(2)}
                  title="Bank 2 Drum Shaping: PAN, RES, DRV, STR (double-tap CC 81 or SHIFT+B5)"
                  className={`px-2.5 py-1 rounded-md text-[11px] font-semibold transition-colors whitespace-nowrap ${
                    activeBank === 2
                      ? 'bg-cyan-400 text-zinc-950'
                      : 'text-zinc-400 hover:text-zinc-100'
                  }`}
                >
                  Bank 2 (4)
                </button>
              </div>
              <span>
                {shiftActive
                  ? 'SHIFT active: CC 74 sets length · B1–B4 pages · B5 toggles Bank · Hold SHIFT+turn K1–K8 for 0.1× fine-tune'
                  : `Speed Dial (CC ${NOCTURN_MIDI.speedDialIn} / LED ${NOCTURN_MIDI.speedDialOut})`}
              </span>
            </div>
            <span className="text-zinc-500">
              {activeAttr.ringMode === 'centerZero'
                ? 'Center-Zero ring · '
                : activeAttr.ringMode === 'singleDot'
                  ? 'Single-Dot ring · '
                  : ''}
              {activeAttr.description}
            </span>
          </div>
          <div className={`grid gap-1.5 ${activeBank === 1 ? 'grid-cols-3 sm:grid-cols-5 lg:grid-cols-9' : 'grid-cols-2 sm:grid-cols-4'}`}>
            {bankAttrs.map((attr) => {
              const globalIdx = KNOB_ATTRIBUTES.findIndex((a) => a.key === attr.key);
              const active = !shiftActive && globalIdx === selectedAttrIndex;
              const shortTitle = attr.label
                .replace('Sample ', '')
                .replace('ADSR ', '')
                .replace('FX ', '')
                .replace(' Cutoff', '')
                .replace('Filter ', '')
                .replace('Stereo ', '')
                .replace(' Offset', '');
              return (
                <button
                  key={attr.key}
                  type="button"
                  onClick={() => onSelectAttrIndex(globalIdx)}
                  title={`${attr.label} (${attr.shortLabel}): ${attr.description} [Ring: ${attr.ringMode}]`}
                  className={`px-2 py-2 rounded-lg text-xs font-medium border transition-colors whitespace-nowrap shrink-0 ${
                    active
                      ? activeBank === 2
                        ? 'bg-cyan-500/15 border-cyan-400 text-cyan-200'
                        : 'bg-amber-500/15 border-amber-400 text-amber-200'
                      : 'bg-zinc-950 border-zinc-800 text-zinc-400 hover:text-zinc-200 hover:border-zinc-700'
                  }`}
                >
                  {attr.shortLabel} · {shortTitle}
                </button>
              );
            })}
          </div>
        </div>

        {/* Encoders + Speed Dial Grid */}
        <div className="grid grid-cols-1 xl:grid-cols-[1fr_210px] gap-6 items-stretch">
          {/* K1–K8 Sample Encoders */}
          <div className="grid grid-cols-2 sm:grid-cols-4 lg:grid-cols-8 gap-2.5">
            {tracks.map((track) => {
              const isSelected = track.index === selectedSample;
              const midiVal = track.params[activeAttr.key];
              const laneHitNow =
                isPlaying &&
                currentStep >= 0 &&
                !track.muted &&
                Boolean(track.steps[currentStep % track.stepLength]);
              return (
                <div
                  key={track.index}
                  className={`relative rounded-xl p-2.5 flex flex-col items-center justify-between gap-2 transition-colors border ${
                    isSelected
                      ? 'bg-zinc-800/80 border-amber-400'
                      : laneHitNow
                        ? 'bg-zinc-900 border-amber-400/70'
                        : 'bg-zinc-950 border-zinc-800 hover:border-zinc-700'
                  }`}
                >
                  {laneHitNow && (
                    <span
                      key={`hit-${track.index}-${currentStep}`}
                      aria-hidden="true"
                      className="pointer-events-none absolute inset-0 rounded-xl border border-amber-300/90 pad-glow-armed seq-lane-flash"
                    />
                  )}
                  <button
                    type="button"
                    onClick={() => onSelectSample(track.index, true)}
                    className={`w-full text-center text-xs font-semibold truncate px-1 py-0.5 rounded transition-colors ${
                      isSelected ? 'text-amber-300' : 'text-zinc-300 hover:text-zinc-100'
                    }`}
                    title={`Select K${track.index + 1} (${track.customSampleName ?? track.name}) — ${track.stepLength} steps`}
                  >
                    K{track.index + 1} · {track.customSampleName ? track.customSampleName.replace(/\.[^.]+$/, '') : track.name}
                  </button>

                  <RotaryEncoder
                    label={activeAttr.shortLabel}
                    sublabel={`${activeAttr.formatValue(midiVal)} · ${track.stepLength}st`}
                    value={midiVal}
                    defaultValue={activeAttr.defaultValue ?? 0}
                    ringMode={activeAttr.ringMode}
                    tooltip={`K${track.index + 1} ${track.customSampleName ?? track.name} — ${activeAttr.label} (${activeAttr.formatValue(midiVal)}). Hold SHIFT while dragging/scrolling for 0.1× fine-tune. Double-click to reset (CC ${NOCTURN_MIDI.knobInBase + track.index}).`}
                    touched={isSelected}
                    onChange={(nextVal, delta, fine) => {
                      onKnobParamChange(track.index, activeAttr.key, nextVal, delta, fine);
                    }}
                    onTouchChange={(touched) => {
                      if (touched) onSelectSample(track.index, false);
                      onKnobTouchChange(track.index, touched);
                    }}
                    accentColor={isSelected ? 'amber' : 'cyan'}
                  />

                  <div className="flex flex-wrap items-center justify-center gap-1 w-full pt-1 border-t border-zinc-800/80">
                    <select
                      value={track.midiNote}
                      onChange={(e) => onSetTrackMidiNote(track.index, Number(e.target.value))}
                      aria-label={`K${track.index + 1} MIDI Out note`}
                      title={`MIDI Out note for K${track.index + 1} (${formatMidiNoteName(track.midiNote)})`}
                      className="text-[9px] font-mono bg-zinc-900 border border-zinc-800 rounded px-1 py-0.5 text-zinc-300 focus:outline-none focus:border-amber-400"
                    >
                      {Array.from({ length: 48 }, (_, n) => 24 + n).map((noteNum) => (
                        <option key={noteNum} value={noteNum}>
                          {formatMidiNoteName(noteNum)}
                        </option>
                      ))}
                    </select>
                    <button
                      type="button"
                      onClick={() => {
                        const nextRoute: OutputRoute =
                          track.outputRoute === 'main'
                            ? 'aux'
                            : track.outputRoute === 'aux'
                              ? 'both'
                              : 'main';
                        onSetTrackOutputRoute(track.index, nextRoute);
                      }}
                      title={`Audio output routing for K${track.index + 1} (Main / Out ${track.index + 1} / Both)`}
                      className={`text-[9px] font-mono px-1.5 py-0.5 rounded border transition-colors ${
                        track.outputRoute === 'main'
                          ? 'bg-zinc-900 border-zinc-800 text-zinc-400'
                          : track.outputRoute === 'aux'
                            ? 'bg-cyan-500/15 border-cyan-500/40 text-cyan-300'
                            : 'bg-amber-500/15 border-amber-500/40 text-amber-200'
                      }`}
                    >
                      {track.outputRoute === 'main'
                        ? 'Main'
                        : track.outputRoute === 'aux'
                          ? `Out${track.index + 1}`
                          : 'Both'}
                    </button>
                  </div>

                  <div className="flex items-center justify-center gap-1 w-full pt-1 border-t border-zinc-800/80">
                    <button
                      type="button"
                      onClick={() => onToggleMute(track.index)}
                      aria-label={track.muted ? `Unmute ${track.name}` : `Mute ${track.name}`}
                      className={`p-1.5 rounded transition-colors ${
                        track.muted
                          ? 'bg-rose-500/20 text-rose-300'
                          : 'text-zinc-400 hover:text-zinc-100 hover:bg-zinc-800'
                      }`}
                      title={track.muted ? 'Unmute track' : 'Mute track'}
                    >
                      {track.muted ? <VolumeX className="w-3.5 h-3.5" /> : <Volume2 className="w-3.5 h-3.5" />}
                    </button>

                    <button
                      type="button"
                      onClick={() => fileInputsRef.current[track.index]?.click()}
                      className="p-1.5 rounded text-zinc-400 hover:text-zinc-100 hover:bg-zinc-800 transition-colors"
                      title="Load custom WAV/MP3/OGG sample"
                    >
                      <Upload className="w-3.5 h-3.5" />
                    </button>
                    {track.customSampleName && (
                      <button
                        type="button"
                        onClick={() => onResetSampleFile(track.index)}
                        className="p-1.5 rounded text-zinc-400 hover:text-amber-300 hover:bg-zinc-800 transition-colors"
                        title="Revert to built-in synth voice"
                      >
                        <RotateCcw className="w-3.5 h-3.5" />
                      </button>
                    )}
                    <input
                      ref={(el) => {
                        fileInputsRef.current[track.index] = el;
                      }}
                      type="file"
                      accept="audio/*"
                      className="hidden"
                      onChange={(e) => {
                        const file = e.target.files?.[0];
                        if (file) onLoadSampleFile(track.index, file);
                        e.target.value = '';
                      }}
                    />
                  </div>
                </div>
              );
            })}
          </div>

          {/* Speed Dial Column (doubles as SHIFT length selector!) */}
          <div
            className={`rounded-xl border p-4 flex flex-col items-center justify-between gap-3 transition-colors ${
              shiftActive
                ? 'bg-cyan-950/30 border-cyan-400'
                : 'bg-zinc-950 border-zinc-800'
            }`}
          >
            <div className="text-xs font-medium text-zinc-200 text-center">
              {heldStep !== null
                ? `Step ${heldStep + 1} Velocity`
                : shiftActive
                  ? `SHIFT · ${activeTrack.stepLength} Steps`
                  : `Bank ${activeBank} · ${posInBank + 1} / ${bankAttrs.length}`}
            </div>

            <RotaryEncoder
              label={
                heldStep !== null
                  ? 'VEL'
                  : shiftActive
                    ? `${activeTrack.stepLength} ST`
                    : activeAttr.shortLabel
              }
              sublabel={
                heldStep !== null
                  ? `Val: ${activeTrack.velocities[heldStep] ?? 96}`
                  : shiftActive
                    ? 'Turn: 16 / 32 / 64'
                    : `CC ${NOCTURN_MIDI.speedDialIn} / Out ${NOCTURN_MIDI.speedDialOut}`
              }
              value={speedDialDisplayVal}
              defaultValue={0}
              ringMode={heldStep !== null ? 'minMax' : 'singleDot'}
              tooltip={
                heldStep !== null
                  ? `Direct velocity editing for Step ${heldStep + 1} (12–127). Release step button to return.`
                  : shiftActive
                    ? 'SHIFT Speed Dial (CC 74): Turn to switch active lane length between 16, 32, and 64 steps.'
                    : `Speed Dial (CC ${NOCTURN_MIDI.speedDialIn}): Selects Bank ${activeBank} attribute. Double-tap CC 81 or press SHIFT+B5 to switch Bank 1 / Bank 2.`
              }
              touched={speedDialTouched || shiftActive || heldStep !== null}
              onChange={onSpeedDialChange}
              onTouchChange={onSpeedDialTouch}
              size="lg"
              accentColor={shiftActive || heldStep !== null ? 'amber' : 'cyan'}
            />

            <div className="w-full space-y-1.5">
              <button
                type="button"
                onClick={onToggleShift}
                aria-pressed={shiftActive}
                className={`w-full py-1.5 px-3 rounded-lg text-xs font-semibold border transition-colors whitespace-nowrap ${
                  shiftActive
                    ? 'bg-cyan-400 text-zinc-950 border-cyan-300'
                    : 'bg-zinc-900 border-zinc-700 text-cyan-300 hover:border-cyan-400/70'
                }`}
                title="Toggle SHIFT mode (or hold physical Speed Dial Push CC 81 on Nocturn)"
              >
                {shiftActive ? 'SHIFT Active (Done)' : 'SHIFT · Steps & Pages'}
              </button>

              <button
                type="button"
                onPointerDown={() => onSpeedDialButton(true)}
                onPointerUp={() => onSpeedDialButton(false)}
                onPointerLeave={() => {
                  if (speedDialButton) onSpeedDialButton(false);
                }}
                className={`w-full py-1.5 px-3 rounded-lg text-[11px] font-medium border transition-colors whitespace-nowrap ${
                  speedDialButton
                    ? 'bg-amber-500/20 border-amber-400 text-amber-200'
                    : 'bg-zinc-900 border-zinc-800 text-zinc-400 hover:text-zinc-200'
                }`}
              >
                Tap: {isPlaying ? 'Stop' : 'Play'} · Hold: SHIFT
              </button>
            </div>
          </div>
        </div>

        {/* Length (16/32/64), Page Selector (1-4), Follow Playhead */}
        <div className="rounded-xl bg-zinc-950 border border-zinc-800 px-4 py-3 flex flex-wrap items-center justify-between gap-3 text-xs">
          <div className="flex flex-wrap items-center gap-3">
            <span className="text-zinc-400">
              K{activeTrack.index + 1} Length
            </span>
            <div className="flex items-center gap-1 p-0.5 rounded-lg bg-zinc-900 border border-zinc-800">
              {STEP_LENGTHS.map((len) => (
                <button
                  key={len}
                  type="button"
                  onClick={() => onSetTrackLength(selectedSample, len)}
                  className={`px-3 py-1 rounded-md font-mono font-semibold transition-colors whitespace-nowrap ${
                    activeTrack.stepLength === len
                      ? 'bg-amber-500 text-zinc-950'
                      : 'text-zinc-400 hover:text-zinc-100'
                  }`}
                >
                  {len}
                </button>
              ))}
            </div>

            <button
              type="button"
              onClick={() => onSetAllTracksLength(activeTrack.stepLength)}
              className="text-xs px-2.5 py-1 rounded-md bg-zinc-900 hover:bg-zinc-800 border border-zinc-800 text-zinc-300 whitespace-nowrap"
              title="Apply this step length to all 8 sample lanes"
            >
              Apply {activeTrack.stepLength} to All
            </button>
          </div>

          <div className="flex flex-wrap items-center gap-2">
            <span className="text-zinc-400">Page</span>
            <div className="flex items-center gap-1 p-0.5 rounded-lg bg-zinc-900 border border-zinc-800">
              {[0, 1, 2, 3].map((p) => {
                const enabled = p < maxPagesForActive;
                const isSelectedPage = activePage === p;
                const isPlayingHere = isPlaying && activeTrackPlayingPage === p;
                return (
                  <button
                    key={p}
                    type="button"
                    disabled={!enabled}
                    onClick={() => onSelectPage(p)}
                    className={`px-2.5 py-1 rounded-md font-mono transition-colors whitespace-nowrap relative ${
                      !enabled
                        ? 'text-zinc-700 cursor-not-allowed'
                        : isSelectedPage
                          ? 'bg-zinc-700 text-zinc-100 font-semibold'
                          : 'text-zinc-400 hover:text-zinc-100'
                    }`}
                  >
                    {p * 16 + 1}–{p * 16 + 16}
                    {isPlayingHere && (
                      <span
                        aria-hidden="true"
                        className="absolute inset-x-1 bottom-0.5 h-0.5 rounded-full bg-amber-300 led-glow-amber"
                      />
                    )}
                  </button>
                );
              })}
            </div>

            {maxPagesForActive > 1 && (
              <button
                type="button"
                onClick={() => onCopyPageToNext(selectedSample, activePage)}
                className="inline-flex items-center gap-1 px-2.5 py-1 rounded-md bg-zinc-900 hover:bg-zinc-800 border border-zinc-800 text-zinc-300 whitespace-nowrap"
                title="Duplicate the visible 16 steps into the next page"
              >
                <Copy className="w-3 h-3" />
                Copy → Next
              </button>
            )}

            <button
              type="button"
              onClick={onToggleFollowPlayhead}
              aria-pressed={followPlayhead}
              className={`px-2.5 py-1 rounded-md border text-xs font-medium whitespace-nowrap transition-colors ${
                followPlayhead
                  ? 'bg-cyan-500/15 border-cyan-400/60 text-cyan-200'
                  : 'bg-zinc-900 border-zinc-800 text-zinc-400 hover:text-zinc-200'
              }`}
              title="Automatically flip Nocturn's 16 physical LEDs to follow the playing page"
            >
              Follow: {followPlayhead ? 'On' : 'Off'}
            </button>
          </div>
        </div>

        {/* 16 Physical Step Buttons (B1–B16) — or SHIFT Overlay */}
        <div className="space-y-3">
          <div className="flex flex-wrap items-center justify-between gap-2 text-xs">
            <span className="text-zinc-400">
              {shiftActive ? (
                <span className="text-cyan-300 font-medium">
                  SHIFT Overlay — B1–B4: Pages · B5: Bank {activeBank === 1 ? '2' : '1'} · B8: Follow · B14–B16: 16 / 32 / 64
                </span>
              ) : (
                <>
                  Showing steps <strong className="text-zinc-100">{pageOffset + 1}–{pageOffset + 16}</strong> of{' '}
                  <strong className="text-zinc-100">{activeTrack.stepLength}</strong> for{' '}
                  <strong className="text-zinc-100">K{activeTrack.index + 1} {activeTrack.customSampleName ?? activeTrack.name}</strong>
                </>
              )}
            </span>

            <div className="flex flex-wrap items-center gap-3">
              <button
                type="button"
                onClick={() => setShowVelocityLane((v) => !v)}
                className="px-2.5 py-1 rounded-lg bg-zinc-950 hover:bg-zinc-800 border border-zinc-800 text-zinc-300 text-xs whitespace-nowrap"
              >
                {showVelocityLane ? 'Hide Velocity' : 'Show Velocity'}
              </button>

              <span className="font-mono tabular-nums text-zinc-500">
                {activeTrack.steps.slice(0, activeTrack.stepLength).filter(Boolean).length} active steps
              </span>
            </div>
          </div>

          {/* Hardware Nocturn 16-LED Mirror Strip (CC 112–127) */}
          <div className="rounded-xl bg-zinc-950 border border-zinc-800/90 px-3 py-2 flex flex-wrap items-center justify-between gap-3">
            <span className="text-[11px] font-mono text-zinc-400 whitespace-nowrap">
              {shiftActive ? 'Hardware LEDs (SHIFT)' : `Hardware LEDs · Ch ${chaseSettings.midiOutChannel}`}
            </span>
            <div
              className="grid gap-1.5 flex-1 max-w-2xl"
              style={{ gridTemplateColumns: 'repeat(16, minmax(0, 1fr))' }}
            >
              {Array.from({ length: 16 }, (_, localIdx) => {
                if (shiftActive) {
                  const lenBtn = activeTrack.stepLength === 16 ? 13 : activeTrack.stepLength === 32 ? 14 : 15;
                  const shiftLit =
                    localIdx === activePage ||
                    (localIdx === 7 && followPlayhead) ||
                    localIdx === lenBtn;
                  const shiftColor =
                    localIdx < 4
                      ? 'bg-cyan-300 led-glow-cyan'
                      : localIdx === 7
                        ? 'bg-emerald-300 led-glow-emerald'
                        : 'bg-amber-300 led-glow-amber';
                  return (
                    <div key={localIdx} className="flex items-center justify-center h-4">
                      <span
                        className={`w-2.5 h-2.5 rounded-full transition-colors ${
                          shiftLit ? shiftColor : 'bg-zinc-800'
                        }`}
                      />
                    </div>
                  );
                }

                const globalIdx = pageOffset + localIdx;
                const isOn = activeTrack.steps[globalIdx];
                const isCurrent = visibleLocalPlayhead === localIdx;
                const isTrail =
                  !isCurrent &&
                  prevLocalPlayhead === localIdx &&
                  !isOn &&
                  chaseSettings.mode === 'glowTrail';
                const chaseOffOnlySkip = chaseSettings.mode === 'offOnly' && isOn;
                const activeChase = isCurrent && chaseSettings.mode !== 'off' && !chaseOffOnlySkip;

                const hwLit = activeChase
                  ? chaseSettings.mode === 'invert'
                    ? !isOn
                    : true
                  : isOn || isTrail;

                let dotClass = 'bg-zinc-800';
                if (activeChase && hwLit) {
                  dotClass = isOn ? 'bg-white led-glow-amber-strong' : 'bg-zinc-100 led-glow-white';
                } else if (isTrail) {
                  dotClass = 'bg-amber-300/65 led-glow-amber';
                } else if (isOn && hwLit) {
                  dotClass = 'bg-amber-400 led-glow-amber';
                }

                return (
                  <div key={localIdx} className="relative flex items-center justify-center h-4">
                    {activeChase && hwLit && (
                      <span
                        key={`rip-${localIdx}-${currentStep}-${sweepStep}`}
                        aria-hidden="true"
                        className={`pointer-events-none absolute w-2.5 h-2.5 rounded-full seq-mirror-ripple ${
                          isOn ? 'bg-amber-300/80' : 'bg-zinc-200/70'
                        }`}
                      />
                    )}
                    <span
                      className={`relative w-2.5 h-2.5 rounded-full transition-opacity duration-100 ${dotClass}`}
                    />
                  </div>
                );
              })}
            </div>
            <span className="text-[11px] font-mono text-zinc-500 whitespace-nowrap hidden sm:inline">
              {chaseSettings.beatRingPulse && isPlaying ? 'CC 80 Beat Pulse' : `LED ON ${chaseSettings.ledOnValue}`}
            </span>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-4 gap-3">
            {BEAT_GROUPS.map((group, groupIdx) => (
              <div key={groupIdx} className="grid grid-cols-4 gap-2">
                {group.map((localIdx) => {
                  const globalIdx = pageOffset + localIdx;

                  if (shiftActive) {
                    const isPageBtn = localIdx < 4;
                    const pageEnabled = localIdx < maxPagesForActive;
                    const isSelectedPage = isPageBtn && activePage === localIdx;
                    const isBankBtn = localIdx === 4;
                    const isFollowBtn = localIdx === 7;
                    const isLenBtn = localIdx >= 13;
                    const lenMap: Record<number, StepLength> = { 13: 16, 14: 32, 15: 64 };
                    const isActiveLen = isLenBtn && activeTrack.stepLength === lenMap[localIdx];

                    let shiftLabel = `B${localIdx + 1}`;
                    let shiftSub = '—';
                    let btnClass = 'bg-zinc-950 border-zinc-900 text-zinc-700 cursor-default';
                    let ledClass = 'bg-zinc-900';

                    if (isPageBtn) {
                      shiftLabel = `P${localIdx + 1}`;
                      shiftSub = `${localIdx * 16 + 1}–${localIdx * 16 + 16}`;
                      if (!pageEnabled) {
                        btnClass = 'bg-zinc-950 border-zinc-800/50 text-zinc-700 cursor-not-allowed';
                      } else if (isSelectedPage) {
                        btnClass = 'bg-cyan-400/25 border-cyan-300 text-cyan-100';
                        ledClass = 'bg-cyan-300';
                      } else {
                        btnClass = 'bg-zinc-900 border-cyan-500/40 text-cyan-300 hover:border-cyan-300';
                        ledClass = 'bg-cyan-700';
                      }
                    } else if (isBankBtn) {
                      shiftLabel = `BNK${activeBank}`;
                      shiftSub = activeBank === 1 ? 'TO B2' : 'TO B1';
                      btnClass =
                        activeBank === 2
                          ? 'bg-cyan-400/25 border-cyan-300 text-cyan-100'
                          : 'bg-zinc-900 border-amber-500/50 text-amber-200 hover:border-amber-300';
                      ledClass = activeBank === 2 ? 'bg-cyan-300' : 'bg-amber-400';
                    } else if (isFollowBtn) {
                      shiftLabel = 'FLW';
                      shiftSub = followPlayhead ? 'ON' : 'OFF';
                      btnClass = followPlayhead
                        ? 'bg-emerald-500/20 border-emerald-400 text-emerald-200'
                        : 'bg-zinc-900 border-zinc-700 text-zinc-300 hover:border-zinc-500';
                      ledClass = followPlayhead ? 'bg-emerald-400' : 'bg-zinc-700';
                    } else if (isLenBtn) {
                      const lenVal = lenMap[localIdx];
                      shiftLabel = `${lenVal}`;
                      shiftSub = 'STEPS';
                      btnClass = isActiveLen
                        ? 'bg-amber-400/25 border-amber-300 text-amber-100'
                        : 'bg-zinc-900 border-amber-500/40 text-amber-300 hover:border-amber-300';
                      ledClass = isActiveLen ? 'bg-amber-300' : 'bg-amber-800';
                    }

                    return (
                      <button
                        key={localIdx}
                        type="button"
                        onClick={() => handleShiftButtonPress(localIdx)}
                        className={`min-h-[84px] rounded-xl border flex flex-col items-center justify-between py-2 px-1 select-none ${btnClass}`}
                      >
                        <span className={`w-6 h-1.5 rounded-full ${ledClass}`} />
                        <span className="font-mono text-sm font-semibold">{shiftLabel}</span>
                        <span className="font-mono text-[9px] opacity-85">{shiftSub}</span>
                      </button>
                    );
                  }

                  const isOn = activeTrack.steps[globalIdx];
                  const velocity = activeTrack.velocities[globalIdx] ?? 96;
                  const isCurrent = visibleLocalPlayhead === localIdx;
                  const isTrail =
                    !isCurrent &&
                    prevLocalPlayhead === localIdx &&
                    chaseSettings.mode === 'glowTrail';
                  const isQuarter = localIdx % 4 === 0;

                  const chaseOffOnlySkip = chaseSettings.mode === 'offOnly' && isOn;
                  const showChase = isCurrent && chaseSettings.mode !== 'off' && !chaseOffOnlySkip;

                  let btnStyle = 'bg-zinc-950 border-zinc-800 text-zinc-500 hover:border-zinc-600';
                  let ledStyle = 'bg-zinc-800';

                  if (isOn && showChase) {
                    if (chaseSettings.mode === 'invert') {
                      btnStyle = 'bg-zinc-900 border-white text-zinc-100 pad-glow-active-off';
                      ledStyle = 'bg-zinc-500';
                    } else {
                      btnStyle = 'bg-amber-300 border-white text-zinc-950 pad-glow-active-on';
                      ledStyle = 'bg-white led-glow-amber-strong';
                    }
                  } else if (isOn) {
                    btnStyle = isTrail
                      ? 'bg-amber-400/30 border-amber-300 text-amber-50 pad-glow-trail'
                      : 'bg-amber-500/20 border-amber-400 text-amber-100 pad-glow-armed';
                    ledStyle = isTrail ? 'bg-amber-200 led-glow-amber-strong' : 'bg-amber-400 led-glow-amber';
                  } else if (showChase) {
                    btnStyle = 'bg-zinc-700 border-zinc-100 text-white pad-glow-active-off';
                    ledStyle = 'bg-white led-glow-white';
                  } else if (isTrail) {
                    btnStyle = 'bg-amber-500/10 border-amber-400/50 text-amber-200 pad-glow-trail';
                    ledStyle = 'bg-amber-300/70 led-glow-amber';
                  }

                  return (
                    <button
                      key={localIdx}
                      type="button"
                      onPointerDown={() => {
                        stepPressHandledRef.current = true;
                        onStepHoldStart(globalIdx);
                      }}
                      onPointerUp={() => {
                        const usedVel = onStepHoldEnd();
                        if (!usedVel) onToggleStep(selectedSample, globalIdx);
                      }}
                      onPointerLeave={() => {
                        if (heldStep === globalIdx) onStepHoldEnd();
                      }}
                      onClick={(e) => {
                        if (stepPressHandledRef.current) {
                          stepPressHandledRef.current = false;
                          e.preventDefault();
                          return;
                        }
                        onToggleStep(selectedSample, globalIdx);
                      }}
                      aria-label={`Step ${globalIdx + 1} ${isOn ? 'on' : 'off'}`}
                      aria-pressed={isOn}
                      title={`B${localIdx + 1} (CC ${NOCTURN_MIDI.buttonInBase + localIdx}) — Tap to toggle step ${globalIdx + 1} · Hold + turn Speed Dial/encoder to edit velocity (${velocity}).`}
                      className={`relative min-h-[84px] rounded-xl border flex flex-col items-center justify-between py-2 px-1 select-none transition-colors duration-100 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-amber-400 ${
                        heldStep === globalIdx ? 'ring-2 ring-cyan-300 ' : ''
                      }${btnStyle} ${
                        showChase ? 'seq-step-hit z-10' : ''
                      }`}
                    >
                      {showChase && (
                        <span
                          key={`halo-${localIdx}-${currentStep}-${sweepStep}`}
                          aria-hidden="true"
                          className={`pointer-events-none absolute inset-0 rounded-xl border-2 seq-step-halo ${
                            isOn ? 'border-amber-200 led-glow-amber-strong' : 'border-zinc-200/80 led-glow-white'
                          }`}
                        />
                      )}
                      <span
                        key={showChase ? `led-${localIdx}-${currentStep}-${sweepStep}` : undefined}
                        className={`relative w-7 h-1.5 rounded-full transition-colors duration-100 ${ledStyle} ${
                          showChase ? 'seq-led-pulse' : ''
                        }`}
                      />
                      <div className="relative flex flex-col items-center leading-tight">
                        <span className="font-mono tabular-nums text-sm font-semibold">
                          {globalIdx + 1}
                        </span>
                        {isOn && (
                          <span className="font-mono tabular-nums text-[10px] opacity-85">
                            {velocity}
                          </span>
                        )}
                      </div>
                      <div className="relative w-full px-1.5 space-y-1">
                        <div className="w-full h-1 rounded-full bg-black/40 overflow-hidden">
                          <div
                            className={`h-full ${
                              isOn && showChase
                                ? 'bg-zinc-950/70'
                                : isOn
                                  ? 'bg-amber-400'
                                  : showChase
                                    ? 'bg-zinc-100'
                                    : 'bg-zinc-700'
                            }`}
                            style={{ width: `${Math.round((velocity / 127) * 100)}%` }}
                          />
                        </div>
                        <div className={`text-[9px] font-mono text-center ${isQuarter ? 'opacity-90' : 'opacity-60'}`}>
                          {isQuarter ? `Bar ${activePage + 1}.${groupIdx + 1}` : `CC ${NOCTURN_MIDI.buttonInBase + localIdx}`}
                        </div>
                      </div>
                    </button>
                  );
                })}
              </div>
            ))}
          </div>

          {/* Per-Step Velocity Lane for Active Page */}
          {showVelocityLane && !shiftActive && (
            <div className="rounded-xl bg-zinc-950 border border-zinc-800 p-3 space-y-2">
              <div className="flex flex-wrap items-center justify-between gap-2 text-xs text-zinc-400">
                <span>
                  Per-Step Velocity · Steps {pageOffset + 1}–{pageOffset + 16} (drag bars 12–127)
                </span>
                <span className="font-mono text-[11px] text-zinc-500">
                  Arrow Up / Down adjusts focused bar
                </span>
              </div>

              <div className="grid gap-1.5" style={{ gridTemplateColumns: 'repeat(16, minmax(0, 1fr))' }}>
                {Array.from({ length: 16 }, (_, localIdx) => {
                  const globalIdx = pageOffset + localIdx;
                  const isOn = activeTrack.steps[globalIdx];
                  const isCurrentVel = visibleLocalPlayhead === localIdx;
                  const vel = activeTrack.velocities[globalIdx] ?? 96;
                  const pct = Math.round((vel / 127) * 100);
                  return (
                    <div key={localIdx} className="flex flex-col items-center gap-1 select-none min-w-0">
                      <div
                        role="slider"
                        tabIndex={0}
                        aria-label={`Step ${globalIdx + 1} velocity`}
                        aria-valuemin={12}
                        aria-valuemax={127}
                        aria-valuenow={vel}
                        onPointerDown={(e) => {
                          e.currentTarget.setPointerCapture(e.pointerId);
                          setDraggingVelStep(globalIdx);
                          updateVelocityFromPointer(globalIdx, e);
                        }}
                        onPointerMove={(e) => {
                          if (draggingVelStep === globalIdx) {
                            updateVelocityFromPointer(globalIdx, e);
                          }
                        }}
                        onPointerUp={(e) => {
                          if (draggingVelStep === globalIdx) {
                            try {
                              e.currentTarget.releasePointerCapture(e.pointerId);
                            } catch {
                              // Ignore release error
                            }
                            setDraggingVelStep(null);
                          }
                        }}
                        onKeyDown={(e) => {
                          if (e.key === 'ArrowUp') {
                            e.preventDefault();
                            onVelocityChange(selectedSample, globalIdx, Math.min(127, vel + 6));
                          } else if (e.key === 'ArrowDown') {
                            e.preventDefault();
                            onVelocityChange(selectedSample, globalIdx, Math.max(12, vel - 6));
                          }
                        }}
                        className={`w-full h-14 rounded-md bg-zinc-900 border relative flex items-end cursor-ns-resize overflow-hidden focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-amber-400 transition-colors duration-100 ${
                          isCurrentVel
                            ? isOn
                              ? 'border-amber-200 led-glow-amber'
                              : 'border-zinc-400'
                            : 'border-zinc-800'
                        }`}
                        title={`Step ${globalIdx + 1}: velocity ${vel}`}
                      >
                        <div
                          className={`w-full ${
                            isCurrentVel && isOn
                              ? 'bg-amber-200'
                              : isOn
                                ? 'bg-amber-500'
                                : isCurrentVel
                                  ? 'bg-zinc-500/90'
                                  : 'bg-zinc-700/70'
                          }`}
                          style={{ height: `${pct}%` }}
                        />
                        <span
                          className={`absolute inset-x-0 top-0.5 text-center font-mono tabular-nums text-[9px] pointer-events-none ${
                            isCurrentVel ? 'text-white font-semibold' : 'text-zinc-300'
                          }`}
                        >
                          {vel}
                        </span>
                      </div>
                      <span
                        className={`text-[9px] font-mono ${
                          isCurrentVel ? 'text-amber-300 font-semibold' : 'text-zinc-500'
                        }`}
                      >
                        {globalIdx + 1}
                      </span>
                    </div>
                  );
                })}
              </div>
            </div>
          )}
        </div>

        {/* Real Nocturn MIDI OUT & Running Light Controls */}
        <div className="pt-4 border-t border-zinc-800 space-y-3">
          <div className="flex flex-wrap items-center justify-between gap-3 text-xs">
            <div className="flex flex-wrap items-center gap-3">
              <label className="flex items-center gap-2 text-zinc-300 whitespace-nowrap">
                <span>Running Light</span>
                <select
                  value={chaseSettings.mode}
                  onChange={(e) =>
                    onChaseSettingsChange({
                      ...chaseSettings,
                      mode: e.target.value as LedChaseMode,
                    })
                  }
                  aria-label="Nocturn LED chase mode"
                  className="bg-zinc-950 border border-zinc-700 rounded-lg px-2.5 py-1.5 text-zinc-200 focus:outline-none focus:border-amber-400"
                >
                  {CHASE_MODES.map((m) => (
                    <option key={m.id} value={m.id}>
                      {m.label}
                    </option>
                  ))}
                </select>
              </label>

              <label className="flex items-center gap-2 text-zinc-300 whitespace-nowrap">
                <span>MIDI Out Ch</span>
                <select
                  value={chaseSettings.midiOutChannel}
                  onChange={(e) =>
                    onChaseSettingsChange({
                      ...chaseSettings,
                      midiOutChannel: Number(e.target.value),
                    })
                  }
                  aria-label="MIDI Output Channel"
                  className="bg-zinc-950 border border-zinc-700 rounded-lg px-2.5 py-1.5 font-mono text-zinc-200 focus:outline-none focus:border-amber-400"
                >
                  {Array.from({ length: 16 }, (_, idx) => idx + 1).map((ch) => (
                    <option key={ch} value={ch}>
                      Ch {ch} ({formatHexByte(0xb0 | (ch - 1))})
                    </option>
                  ))}
                </select>
              </label>

              <label className="flex items-center gap-2 text-zinc-300 whitespace-nowrap">
                <span>LED ON Val</span>
                <select
                  value={chaseSettings.ledOnValue}
                  onChange={(e) =>
                    onChaseSettingsChange({
                      ...chaseSettings,
                      ledOnValue: Number(e.target.value),
                    })
                  }
                  aria-label="LED ON CC value"
                  className="bg-zinc-950 border border-zinc-700 rounded-lg px-2 py-1.5 font-mono text-zinc-200 focus:outline-none focus:border-amber-400"
                >
                  <option value={127}>127</option>
                  <option value={1}>1</option>
                </select>
              </label>

              <label className="flex items-center gap-2 text-zinc-300 whitespace-nowrap">
                <span>Blink Gate</span>
                <input
                  type="range"
                  min={15}
                  max={95}
                  value={chaseSettings.gatePercent}
                  onChange={(e) =>
                    onChaseSettingsChange({
                      ...chaseSettings,
                      gatePercent: Number(e.target.value),
                    })
                  }
                  aria-label="LED chase blink gate width"
                  className="w-20 accent-amber-400 cursor-pointer"
                />
                <span className="font-mono tabular-nums text-zinc-100 w-9">{chaseSettings.gatePercent}%</span>
              </label>

              <label className="flex items-center gap-2 text-zinc-300 whitespace-nowrap" title="Delay between sequential LED CC writes on lane switch so autocrap USB doesn't drop packets">
                <span>USB Pace</span>
                <input
                  type="range"
                  min={0}
                  max={8}
                  value={chaseSettings.paceMs}
                  onChange={(e) =>
                    onChaseSettingsChange({
                      ...chaseSettings,
                      paceMs: Number(e.target.value),
                    })
                  }
                  aria-label="USB MIDI LED packet spacing in milliseconds"
                  className="w-16 accent-amber-400 cursor-pointer"
                />
                <span className="font-mono tabular-nums text-zinc-100 w-7">{chaseSettings.paceMs}ms</span>
              </label>
            </div>

            <button
              type="button"
              onClick={onTestLedSweep}
              className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg bg-zinc-800 hover:bg-zinc-700 text-amber-200 text-xs font-medium whitespace-nowrap shrink-0"
              title={
                hasMidiOutput
                  ? 'Clear all LEDs and sweep 1 through 16 on the connected Nocturn'
                  : 'Run a visual 1–16 chase sweep and log all MIDI OUT packets'
              }
            >
              <Zap className="w-3.5 h-3.5" />
              Test LED Sweep
            </button>
          </div>

          <div className="flex flex-wrap items-center gap-5 text-xs text-zinc-300">
            <label className="inline-flex items-center gap-2 cursor-pointer whitespace-nowrap">
              <input
                type="checkbox"
                checked={chaseSettings.autoSelectOnKnobTurn}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    autoSelectOnKnobTurn: e.target.checked,
                  })
                }
                className="rounded border-zinc-600 bg-zinc-950 accent-amber-400"
              />
              <span>Auto-select lane &amp; reload Nocturn LEDs on K1–K8 turn</span>
            </label>

            <label className="inline-flex items-center gap-2 cursor-pointer whitespace-nowrap">
              <input
                type="checkbox"
                checked={chaseSettings.autoDetectChannel}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    autoDetectChannel: e.target.checked,
                  })
                }
                className="rounded border-zinc-600 bg-zinc-950 accent-amber-400"
              />
              <span>Auto-match incoming Nocturn MIDI channel (0-idx 13 → Ch 14 / 0xBD)</span>
            </label>

            <label className="inline-flex items-center gap-2 cursor-pointer whitespace-nowrap">
              <input
                type="checkbox"
                checked={chaseSettings.beatRingPulse}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    beatRingPulse: e.target.checked,
                  })
                }
                className="rounded border-zinc-600 bg-zinc-950 accent-amber-400"
              />
              <span>Pulse Speed Dial ring on beat (CC 80)</span>
            </label>
          </div>

          <div className="pt-2 border-t border-zinc-800/70 flex flex-wrap items-center gap-4 text-xs text-zinc-300">
            <label className="flex items-center gap-2 whitespace-nowrap" title="Raw relative mode prevents value jumps when switching Speed Dial attributes or presets">
              <span className="text-zinc-400">Encoder Mode</span>
              <select
                value={chaseSettings.encoderMode}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    encoderMode: e.target.value as EncoderMode,
                  })
                }
                className="bg-zinc-950 border border-zinc-700 rounded-lg px-2 py-1 font-mono text-zinc-200 focus:outline-none focus:border-amber-400"
              >
                <option value="raw">RAW (Relative)</option>
                <option value="accumulate">Accumulate</option>
              </select>
            </label>

            <label className="flex items-center gap-2 whitespace-nowrap" title="Preferred Nocturn transport backend (built-in IOKit/libusb direct USB in native plugin)">
              <span className="text-zinc-400">Transport</span>
              <select
                value={chaseSettings.transportBackend}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    transportBackend: e.target.value as TransportBackend,
                  })
                }
                className="bg-zinc-950 border border-zinc-700 rounded-lg px-2 py-1 font-mono text-zinc-200 focus:outline-none focus:border-amber-400"
              >
                <option value="auto">Auto</option>
                <option value="directUsb">Direct USB</option>
                <option value="autocrapMidi">autocrap MIDI</option>
                <option value="osc">OSC</option>
              </select>
            </label>

            <label className="inline-flex items-center gap-2 cursor-pointer whitespace-nowrap" title="Send live MIDI Note On/Off events out for triggered steps">
              <input
                type="checkbox"
                checked={chaseSettings.midiNoteOutEnabled}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    midiNoteOutEnabled: e.target.checked,
                  })
                }
                className="rounded border-zinc-600 bg-zinc-950 accent-cyan-400"
              />
              <span>MIDI Note Out</span>
            </label>

            <label className="inline-flex items-center gap-2 cursor-pointer whitespace-nowrap" title="Send K1–K8 on separate MIDI channels 1–8 instead of a single drum channel">
              <input
                type="checkbox"
                checked={chaseSettings.midiNotePerLaneChannels}
                onChange={(e) =>
                  onChaseSettingsChange({
                    ...chaseSettings,
                    midiNotePerLaneChannels: e.target.checked,
                  })
                }
                className="rounded border-zinc-600 bg-zinc-950 accent-cyan-400"
              />
              <span>Per-Lane Ch (1–8)</span>
            </label>

            {!chaseSettings.midiNotePerLaneChannels && (
              <label className="flex items-center gap-1.5 whitespace-nowrap">
                <span className="text-zinc-400">Note Ch</span>
                <select
                  value={chaseSettings.midiNoteGlobalChannel}
                  onChange={(e) =>
                    onChaseSettingsChange({
                      ...chaseSettings,
                      midiNoteGlobalChannel: Number(e.target.value),
                    })
                  }
                  className="bg-zinc-950 border border-zinc-700 rounded-lg px-2 py-1 font-mono text-zinc-200 focus:outline-none focus:border-amber-400"
                >
                  {Array.from({ length: 16 }, (_, idx) => idx + 1).map((ch) => (
                    <option key={ch} value={ch}>
                      Ch {ch}
                    </option>
                  ))}
                </select>
              </label>
            )}
          </div>
        </div>

        {/* Crossfader Bar (8-bit, seq [72, 73]) */}
        <div className="pt-4 border-t border-zinc-800 flex flex-col md:flex-row md:items-center gap-4">
          <div className="flex items-center gap-2 shrink-0">
            <span className="text-xs font-medium text-zinc-300 whitespace-nowrap">Crossfader</span>
            <div className="flex items-center gap-1 p-1 rounded-lg bg-zinc-950 border border-zinc-800">
              {([
                { id: 'swing', label: 'Swing' },
                { id: 'masterVolume', label: 'Master' },
                { id: 'fxMix', label: 'FX Return' },
              ] as { id: CrossfaderTarget; label: string }[]).map((opt) => (
                <button
                  key={opt.id}
                  type="button"
                  onClick={() => onXfaderTargetChange(opt.id)}
                  className={`px-2.5 py-1 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 ${
                    xfaderTarget === opt.id
                      ? 'bg-zinc-800 text-zinc-100'
                      : 'text-zinc-400 hover:text-zinc-200'
                  }`}
                >
                  {opt.label}
                </button>
              ))}
            </div>
          </div>

          <input
            type="range"
            min={0}
            max={255}
            value={xfaderValue}
            onChange={(e) => onXfaderChange(Number(e.target.value))}
            aria-label="Crossfader"
            className="flex-1 h-2 bg-zinc-800 rounded-lg appearance-none cursor-pointer accent-amber-400"
          />

          <div className="font-mono tabular-nums text-xs text-zinc-400 whitespace-nowrap shrink-0">
            seq [72, 73] · {xfaderValue} / 255
          </div>
        </div>
      </div>

      {/* Full 8-Lane Pattern Matrix Overview (Active Page 16 or Full Loop up to 64) */}
      <div className="rounded-xl bg-zinc-900 border border-zinc-800 overflow-hidden">
        <div className="px-4 py-3 border-b border-zinc-800 flex flex-wrap items-center justify-between gap-2">
          <div className="flex items-center gap-3">
            <h3 className="text-sm font-semibold text-zinc-100">All 8 Sample Lanes</h3>
            <span className="text-xs font-mono text-zinc-500">
              Max loop: {maxLoopLength} steps · LCM export: {lcmLoopSteps}st
            </span>
          </div>
          <div className="flex items-center gap-1 p-0.5 rounded-lg bg-zinc-950 border border-zinc-800 text-xs">
            <button
              type="button"
              onClick={() => setMatrixView('page')}
              className={`px-2.5 py-1 rounded-md font-medium transition-colors whitespace-nowrap ${
                matrixView === 'page' ? 'bg-zinc-800 text-zinc-100' : 'text-zinc-400 hover:text-zinc-200'
              }`}
            >
              Page {activePage + 1} ({pageOffset + 1}–{pageOffset + 16})
            </button>
            <button
              type="button"
              onClick={() => setMatrixView('all')}
              className={`px-2.5 py-1 rounded-md font-medium transition-colors whitespace-nowrap ${
                matrixView === 'all' ? 'bg-zinc-800 text-zinc-100' : 'text-zinc-400 hover:text-zinc-200'
              }`}
            >
              Full {maxLoopLength} Steps
            </button>
          </div>
        </div>

        <div className="overflow-x-auto">
          <div className={matrixView === 'all' && maxLoopLength > 16 ? 'min-w-[980px] p-3 space-y-1.5' : 'min-w-[780px] p-3 space-y-1.5'}>
            {tracks.map((track) => {
              const isSelected = track.index === selectedSample;
              const startIdx = matrixView === 'page' ? pageOffset : 0;
              const colCount = matrixView === 'page' ? 16 : maxLoopLength;
              const trackLocalStep = isPlaying && currentStep >= 0 ? currentStep % track.stepLength : -1;

              return (
                <div
                  key={track.index}
                  className="grid gap-1 items-center rounded-lg p-1"
                  style={{
                    gridTemplateColumns: `186px repeat(${colCount}, minmax(0, 1fr))`,
                    backgroundColor: isSelected ? 'rgba(39, 39, 42, 0.7)' : 'transparent',
                  }}
                >
                  <button
                    type="button"
                    onClick={() => onSelectSample(track.index, true)}
                    className={`flex items-center justify-between px-2.5 py-1.5 rounded-md text-left text-xs ${
                      isSelected
                        ? 'text-amber-200 font-semibold'
                        : track.muted
                          ? 'text-zinc-500 line-through'
                          : 'text-zinc-300 hover:text-zinc-100'
                    }`}
                  >
                    <span className="truncate">
                      K{track.index + 1} · {track.customSampleName ? track.customSampleName.replace(/\.[^.]+$/, '') : track.name}
                    </span>
                    <span className="font-mono tabular-nums text-[10px] text-zinc-500 ml-1 shrink-0">
                      {track.stepLength}st
                    </span>
                  </button>

                  {Array.from({ length: colCount }, (_, i) => {
                    const globalIdx = startIdx + i;
                    const inBounds = globalIdx < track.stepLength;
                    const isOn = inBounds && track.steps[globalIdx];
                    const isCurrent = inBounds && trackLocalStep === globalIdx;
                    const velPct = Math.max(25, Math.round(((track.velocities[globalIdx] ?? 96) / 127) * 100));
                    const barSep =
                      matrixView === 'all'
                        ? i > 0 && i % 16 === 0
                          ? 'ml-1.5'
                          : i > 0 && i % 4 === 0
                            ? 'ml-0.5'
                            : ''
                        : i > 0 && i % 4 === 0
                          ? 'ml-1'
                          : '';

                    return (
                      <button
                        key={globalIdx}
                        type="button"
                        disabled={!inBounds}
                        onClick={() => onToggleStep(track.index, globalIdx)}
                        aria-label={`${track.name} step ${globalIdx + 1}`}
                        className={`h-7 rounded relative overflow-hidden transition-colors duration-75 ${barSep} ${
                          !inBounds
                            ? 'bg-zinc-950/40 border border-zinc-900 cursor-not-allowed'
                            : isOn && isCurrent
                              ? 'bg-amber-200 border border-white led-glow-amber-strong seq-step-hit z-10'
                              : isOn
                                ? track.muted
                                  ? 'bg-zinc-700'
                                  : 'bg-zinc-900 border border-amber-500/60 hover:border-amber-300'
                                : isCurrent
                                  ? 'bg-zinc-500 border border-zinc-200 led-glow-white'
                                  : globalIdx % 4 === 0
                                    ? 'bg-zinc-800 hover:bg-zinc-700'
                                    : 'bg-zinc-950 hover:bg-zinc-800 border border-zinc-800/80'
                        }`}
                      >
                        {isOn && !isCurrent && (
                          <div
                            className={`absolute inset-x-0 bottom-0 ${
                              track.muted ? 'bg-zinc-500' : 'bg-amber-500/85'
                            }`}
                            style={{ height: `${velPct}%` }}
                          />
                        )}
                      </button>
                    );
                  })}
                </div>
              );
            })}
          </div>
        </div>
      </div>

      {/* Hardware MIDI Map Footer Reference */}
      <div className="px-1 flex flex-wrap items-center gap-x-4 gap-y-1 text-xs font-mono text-zinc-500">
        <span>Out Ch {chaseSettings.midiOutChannel} ({outStatusHex})</span>
        <span>K1–K8: CC 64–71</span>
        <span>Steps B1–B16: CC 112–127</span>
        <span>Speed Dial: CC 74 / LED 80</span>
        <span>Tap CC 81: Play/Stop · 2×Tap: Bank 1/2 · Hold: SHIFT</span>
        <span>SHIFT+B1–B4: Pages · B5: Bank · B8: Follow · B14–B16: 16/32/64 · Hold Step+Turn: Velocity</span>
      </div>
    </div>
  );
};

export const StepSequencerTab = memo(StepSequencerTabInner);
