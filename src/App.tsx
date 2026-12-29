import React, { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { Download, Radio, Sliders } from 'lucide-react';
import { downloadNativePluginZip } from './utils/zipBuilder';
import { INITIAL_PLIST_SETTINGS, PRESET_CONFIGS } from './data/presets';
import {
  DEFAULT_LED_CHASE_SETTINGS,
  DEFAULT_STEP_VELOCITY,
  KNOB_ATTRIBUTES,
  MAX_STEPS,
  NOCTURN_MIDI,
  PATTERN_PRESETS,
  createInitialTracks,
  expandTo64Steps,
  expandTo64Velocities,
} from './data/sequencerPresets';
import { drumEngine } from './audio/drumEngine';
import type {
  AutocrapConfig,
  ExpandedControl,
  PlistSettings,
  PresetKey,
  SignalLogEntry,
} from './types/autocrap';
import type {
  CrossfaderTarget,
  KnobAttribute,
  LedChaseSettings,
  SampleTrack,
  SavedPattern,
  StepLength,
} from './types/sequencer';
import {
  buildMidiBytes,
  expandConfigMappings,
  formatHexByte,
  getOscOutAddr,
  isMidiInterface,
} from './utils/mappingEngine';
import { StepSequencerTab } from './components/StepSequencerTab';
import { NocturnHardware } from './components/NocturnHardware';
import { SignalMonitor } from './components/SignalMonitor';
import { ConfigEditorTab } from './components/ConfigEditorTab';
import { LaunchDaemonTab } from './components/LaunchDaemonTab';
import { HelpTab } from './components/HelpTab';
import { AboutModal } from './components/AboutModal';

type TabKey = 'sequencer' | 'controller' | 'config' | 'daemon' | 'help';

const APP_VERSION = '1.7.0.0';
const SAVED_PATTERNS_KEY = 'nocturn_saved_patterns_v1';
const CHASE_SETTINGS_KEY = 'nocturn_led_chase_v2';
const MAX_LOGS = 48;

function nowTimeLabel(): string {
  const d = new Date();
  return d.toLocaleTimeString('en-GB', { hour12: false }) + '.' + String(d.getMilliseconds()).padStart(3, '0');
}

function loadSavedPatterns(): SavedPattern[] {
  try {
    const raw = window.localStorage.getItem(SAVED_PATTERNS_KEY);
    if (!raw) return [];
    const parsed = JSON.parse(raw);
    if (!Array.isArray(parsed)) return [];
    return (parsed as SavedPattern[]).map((pat) => ({
      ...pat,
      projectTitle: typeof pat.projectTitle === 'string' ? pat.projectTitle : '',
      tracks: Array.isArray(pat.tracks)
        ? pat.tracks.map((t) => ({
            ...t,
            params: {
              ...t.params,
              pitch: typeof t.params?.pitch === 'number' ? t.params.pitch : 64,
            },
          }))
        : [],
    }));
  } catch {
    return [];
  }
}

function loadChaseSettings(): LedChaseSettings {
  try {
    const raw = window.localStorage.getItem(CHASE_SETTINGS_KEY);
    if (!raw) return { ...DEFAULT_LED_CHASE_SETTINGS };
    const parsed = JSON.parse(raw) as Partial<LedChaseSettings>;
    return {
      mode:
        parsed.mode === 'glowTrail' ||
        parsed.mode === 'invert' ||
        parsed.mode === 'pulseOn' ||
        parsed.mode === 'offOnly' ||
        parsed.mode === 'off'
          ? parsed.mode
          : DEFAULT_LED_CHASE_SETTINGS.mode,
      gatePercent:
        typeof parsed.gatePercent === 'number'
          ? Math.max(15, Math.min(95, parsed.gatePercent))
          : DEFAULT_LED_CHASE_SETTINGS.gatePercent,
      autoSelectOnKnobTurn:
        typeof parsed.autoSelectOnKnobTurn === 'boolean'
          ? parsed.autoSelectOnKnobTurn
          : DEFAULT_LED_CHASE_SETTINGS.autoSelectOnKnobTurn,
      syncOnEveryEvent:
        typeof parsed.syncOnEveryEvent === 'boolean'
          ? parsed.syncOnEveryEvent
          : DEFAULT_LED_CHASE_SETTINGS.syncOnEveryEvent,
      midiOutChannel:
        typeof parsed.midiOutChannel === 'number'
          ? Math.max(1, Math.min(16, Math.round(parsed.midiOutChannel)))
          : DEFAULT_LED_CHASE_SETTINGS.midiOutChannel,
      autoDetectChannel:
        typeof parsed.autoDetectChannel === 'boolean'
          ? parsed.autoDetectChannel
          : DEFAULT_LED_CHASE_SETTINGS.autoDetectChannel,
      ledOnValue: parsed.ledOnValue === 1 ? 1 : 127,
      paceMs:
        typeof parsed.paceMs === 'number'
          ? Math.max(0, Math.min(8, Math.round(parsed.paceMs)))
          : DEFAULT_LED_CHASE_SETTINGS.paceMs,
      beatRingPulse:
        typeof parsed.beatRingPulse === 'boolean'
          ? parsed.beatRingPulse
          : DEFAULT_LED_CHASE_SETTINGS.beatRingPulse,
    };
  } catch {
    return { ...DEFAULT_LED_CHASE_SETTINGS };
  }
}

const dialValToLength = (val: number): StepLength => (val < 42 ? 16 : val < 85 ? 32 : 64);
const lengthToDialVal = (len: StepLength): number => (len === 16 ? 0 : len === 32 ? 64 : 127);

export const App: React.FC = () => {
  const [activeTab, setActiveTab] = useState<TabKey>('sequencer');
  const [aboutOpen, setAboutOpen] = useState<boolean>(false);
  const [presetKey, setPresetKey] = useState<PresetKey>('nocturn-midi');
  const [config, setConfig] = useState<AutocrapConfig>(PRESET_CONFIGS['nocturn-midi'].config);
  const [configJson, setConfigJson] = useState<string>(() =>
    JSON.stringify(PRESET_CONFIGS['nocturn-midi'].config, null, 2)
  );
  const [configError, setConfigError] = useState<string | null>(null);

  // Step Sequencer state (8 samples K1-K8, up to 64 steps per lane, 4 pages of 16, Speed Dial SHIFT)
  const [tracks, setTracks] = useState<SampleTrack[]>(() => createInitialTracks());
  const [selectedSample, setSelectedSample] = useState<number>(0);
  const [selectedAttrIndex, setSelectedAttrIndex] = useState<number>(0);
  const [activePage, setActivePage] = useState<number>(0); // 0..3
  const [followPlayhead, setFollowPlayhead] = useState<boolean>(true);
  const [shiftActive, setShiftActive] = useState<boolean>(false);
  const [isPlaying, setIsPlaying] = useState<boolean>(false);
  const [currentStep, setCurrentStep] = useState<number>(-1); // global 0..63
  const [sweepStep, setSweepStep] = useState<number>(-1);
  const [bpm, setBpm] = useState<number>(PATTERN_PRESETS[0].bpm);
  const [swing, setSwing] = useState<number>(PATTERN_PRESETS[0].swing);
  const [patternPresetId, setPatternPresetId] = useState<string>(PATTERN_PRESETS[0].id);
  const [xfaderTarget, setXfaderTarget] = useState<CrossfaderTarget>('swing');
  const [chaseSettings, setChaseSettings] = useState<LedChaseSettings>(() => loadChaseSettings());
  const [savedPatterns, setSavedPatterns] = useState<SavedPattern[]>(() => loadSavedPatterns());

  // Raw Virtual Controller state
  const [knobValues, setKnobValues] = useState<number[]>(() => [24, 48, 64, 90, 110, 52, 76, 32]);
  const [knobTouches, setKnobTouches] = useState<boolean[]>(() => Array(8).fill(false));
  const [buttonStates, setButtonStates] = useState<boolean[]>(() => {
    const arr = Array(16).fill(false);
    arr[0] = true;
    arr[3] = true;
    arr[8] = true;
    return arr;
  });
  const [speedDialValue, setSpeedDialValue] = useState(64);
  const [speedDialTouched, setSpeedDialTouched] = useState(false);
  const [speedDialButton, setSpeedDialButton] = useState(false);
  const [xfaderValue, setXfaderValue] = useState(48);
  const [xfaderTouched, setXfaderTouched] = useState(false);

  // Throttled Signal Monitor logs
  const [logs, setLogs] = useState<SignalLogEntry[]>([]);
  const pendingLogsRef = useRef<SignalLogEntry[]>([]);
  const logFlushTimerRef = useRef<number | null>(null);

  const [plistSettings, setPlistSettings] = useState<PlistSettings>(INITIAL_PLIST_SETTINGS);

  // Web MIDI API state
  const [midiSupported] = useState<boolean>(
    () => typeof navigator !== 'undefined' && typeof navigator.requestMIDIAccess === 'function'
  );
  const [midiOutputs, setMidiOutputs] = useState<MIDIOutput[]>([]);
  const [selectedOutputId, setSelectedOutputId] = useState<string>('');
  const [detectedMidiInfo, setDetectedMidiInfo] = useState<string | null>(null);
  const [midiNotice, setMidiNotice] = useState<string | null>(null);

  const logSeqRef = useRef(0);
  const tracksRef = useRef(tracks);
  const selectedSampleRef = useRef(selectedSample);
  const selectedAttrIndexRef = useRef(selectedAttrIndex);
  const activePageRef = useRef(activePage);
  const followPlayheadRef = useRef(followPlayhead);
  const shiftActiveRef = useRef(shiftActive);
  const shiftPressTimeRef = useRef<number>(0);
  const shiftActionUsedRef = useRef<boolean>(false);
  const bpmRef = useRef(bpm);
  const swingRef = useRef(swing);
  const isPlayingRef = useRef(isPlaying);
  const midiOutputsRef = useRef(midiOutputs);
  const selectedOutputIdRef = useRef(selectedOutputId);
  const chaseSettingsRef = useRef(chaseSettings);
  const xfaderTargetRef = useRef(xfaderTarget);
  const activeTabRef = useRef(activeTab);

  // Paced LED sync & running light timers
  const ledQueueTimersRef = useRef<number[]>([]);
  const visualTimersRef = useRef<number[]>([]);
  const gateRestoreTimersRef = useRef<(number | null)[]>(Array(16).fill(null));
  const dialRestoreTimerRef = useRef<number | null>(null);
  const sweepTimerRef = useRef<number | null>(null);
  const xfaderCoarseRef = useRef<number>(0);

  useEffect(() => {
    tracksRef.current = tracks;
  }, [tracks]);
  useEffect(() => {
    selectedSampleRef.current = selectedSample;
  }, [selectedSample]);
  useEffect(() => {
    selectedAttrIndexRef.current = selectedAttrIndex;
  }, [selectedAttrIndex]);
  useEffect(() => {
    activePageRef.current = activePage;
  }, [activePage]);
  useEffect(() => {
    followPlayheadRef.current = followPlayhead;
  }, [followPlayhead]);
  useEffect(() => {
    shiftActiveRef.current = shiftActive;
  }, [shiftActive]);
  useEffect(() => {
    bpmRef.current = bpm;
    drumEngine.setBpm(bpm);
  }, [bpm]);
  useEffect(() => {
    swingRef.current = swing;
  }, [swing]);
  useEffect(() => {
    isPlayingRef.current = isPlaying;
  }, [isPlaying]);
  useEffect(() => {
    midiOutputsRef.current = midiOutputs;
  }, [midiOutputs]);
  useEffect(() => {
    selectedOutputIdRef.current = selectedOutputId;
  }, [selectedOutputId]);
  useEffect(() => {
    activeTabRef.current = activeTab;
  }, [activeTab]);
  useEffect(() => {
    chaseSettingsRef.current = chaseSettings;
    try {
      window.localStorage.setItem(CHASE_SETTINGS_KEY, JSON.stringify(chaseSettings));
    } catch {
      // Ignore storage quota errors
    }
  }, [chaseSettings]);
  useEffect(() => {
    try {
      window.localStorage.setItem(SAVED_PATTERNS_KEY, JSON.stringify(savedPatterns));
    } catch {
      // Ignore storage quota errors
    }
  }, [savedPatterns]);
  useEffect(() => {
    xfaderTargetRef.current = xfaderTarget;
  }, [xfaderTarget]);

  const clearLedQueue = useCallback(() => {
    for (const id of ledQueueTimersRef.current) window.clearTimeout(id);
    ledQueueTimersRef.current = [];
  }, []);

  useEffect(() => {
    return () => {
      clearLedQueue();
      for (const id of visualTimersRef.current) window.clearTimeout(id);
      for (const id of gateRestoreTimersRef.current) {
        if (id !== null) window.clearTimeout(id);
      }
      if (dialRestoreTimerRef.current !== null) window.clearTimeout(dialRestoreTimerRef.current);
      if (sweepTimerRef.current !== null) window.clearTimeout(sweepTimerRef.current);
      if (logFlushTimerRef.current !== null) window.clearTimeout(logFlushTimerRef.current);
    };
  }, [clearLedQueue]);

  const controls = useMemo(() => expandConfigMappings(config), [config]);
  const interfaceMode: 'Midi' | 'Osc' = isMidiInterface(config) ? 'Midi' : 'Osc';
  const oscOutAddr = getOscOutAddr(config);

  const findControl = useCallback(
    (name: string): ExpandedControl | undefined => controls.find((c) => c.name === name),
    [controls]
  );

  // Batch log flushes (max ~10Hz) so knob drags never stall Web Audio
  const enqueueLog = useCallback((entry: SignalLogEntry) => {
    pendingLogsRef.current.unshift(entry);
    if (pendingLogsRef.current.length > MAX_LOGS) {
      pendingLogsRef.current.length = MAX_LOGS;
    }
    if (logFlushTimerRef.current !== null) return;
    logFlushTimerRef.current = window.setTimeout(() => {
      logFlushTimerRef.current = null;
      const batch = pendingLogsRef.current;
      pendingLogsRef.current = [];
      if (batch.length === 0) return;
      setLogs((prev) => [...batch, ...prev].slice(0, MAX_LOGS));
    }, 90);
  }, []);

  const handleClearLogs = useCallback(() => {
    pendingLogsRef.current = [];
    setLogs([]);
  }, []);

  const sendMidiCc = useCallback((ccNum: number, value: number, channelOverride?: number) => {
    const outId = selectedOutputIdRef.current;
    if (!outId) return;
    const out = midiOutputsRef.current.find((o) => o.id === outId);
    if (!out) return;
    const ch = channelOverride ?? chaseSettingsRef.current.midiOutChannel;
    const bytes = buildMidiBytes(ch, ccNum, Math.max(0, Math.min(127, Math.round(value))));
    try {
      out.send(bytes);
    } catch {
      // Device may have disconnected
    }
  }, []);

  const pushLog = useCallback(
    (
      direction: 'IN' | 'OUT',
      ctrl: ExpandedControl | undefined,
      fallbackName: string,
      value: number,
      rawDelta?: number,
      overrideCcNum?: number,
      channelOverride?: number
    ) => {
      const name = ctrl?.name ?? fallbackName;
      const oscAddr = ctrl?.oscAddr ?? `/${fallbackName}`;
      const endpoint =
        direction === 'IN'
          ? `EP ${formatHexByte(128 + config.in_endpoint)}`
          : `EP ${formatHexByte(config.out_endpoint)}`;

      const midiChannel =
        channelOverride ??
        (direction === 'OUT'
          ? chaseSettingsRef.current.midiOutChannel
          : ctrl?.midiChannel ?? chaseSettingsRef.current.midiOutChannel);
      const midiNum = overrideCcNum ?? ctrl?.midiNum ?? ctrl?.ctrlInNum ?? 0;
      const ccVal =
        ctrl?.logicType === 'EightBitLogic'
          ? value >> 1
          : Math.max(0, Math.min(127, Math.round(value)));
      const [status, d1, d2] = buildMidiBytes(midiChannel, midiNum, ccVal);

      if (direction === 'IN' && activeTabRef.current === 'controller') {
        sendMidiCc(midiNum, ccVal, midiChannel);
      }

      const rawVal = rawDelta !== undefined && ctrl?.mode === 'Raw' ? rawDelta : value;
      const rawPacket = ctrl?.ctrlInSequence
        ? `${endpoint} seq[${ctrl.ctrlInSequence.join(',')}] = ${value}`
        : `${endpoint} #${direction === 'IN' ? ctrl?.ctrlInNum ?? '?' : overrideCcNum ?? ctrl?.ctrlOutNum ?? '?'} = ${rawVal}`;

      const midiSummary = `Ch ${midiChannel} ${ctrl?.midiKind ?? 'Cc'} #${midiNum} = ${ccVal} [${formatHexByte(status)} ${formatHexByte(d1)} ${formatHexByte(d2)}]`;
      const oscSummary =
        ctrl?.logicType === 'EightBitLogic'
          ? `${oscAddr} ${value} (norm ${(value / 255).toFixed(3)}) -> ${oscOutAddr}`
          : `${oscAddr} ${rawVal} -> ${oscOutAddr}`;

      logSeqRef.current += 1;
      enqueueLog({
        id: `${logSeqRef.current}-${name}`,
        timestamp: nowTimeLabel(),
        direction,
        controlName: name,
        oscAddr,
        rawPacket,
        midiSummary,
        oscSummary,
        value: rawVal,
        endpoint,
      });
    },
    [config.in_endpoint, config.out_endpoint, enqueueLog, oscOutAddr, sendMidiCc]
  );

  const sendAndLogMidiOut = useCallback(
    (ccNum: number, value: number, label: string, ctrl?: ExpandedControl) => {
      const clamped = Math.max(0, Math.min(127, Math.round(value)));
      const ch = chaseSettingsRef.current.midiOutChannel;
      sendMidiCc(ccNum, clamped, ch);
      pushLog('OUT', ctrl, label, clamped, undefined, ccNum, ch);
    },
    [pushLog, sendMidiCc]
  );

  /**
   * Reliable hardware Nocturn LED sync (supports both normal page steps & SHIFT overlay!):
   * - Normal mode: Clear ALL 16 button LEDs (0) -> light ONLY active steps on the visible 16-step page.
   * - SHIFT mode: Clear ALL 16 -> light active Page LED (B1-B4), Follow LED (B8), and Length LED (B14/B15/B16),
   *   and set Speed Dial LED collar (CC 80) to show 16/32/64!
   */
  const syncHardwareLeds = useCallback(
    (
      sampleIdx: number,
      attrIdx: number,
      allTracks: SampleTrack[],
      logSummary = false,
      pageOverride?: number,
      shiftOverride?: boolean
    ) => {
      const track = allTracks[sampleIdx];
      if (!track) return;
      const attr = KNOB_ATTRIBUTES[attrIdx];
      const page = pageOverride ?? Math.min(activePageRef.current, track.stepLength / 16 - 1);
      const isShift = shiftOverride ?? shiftActiveRef.current;
      const { paceMs, ledOnValue, midiOutChannel } = chaseSettingsRef.current;
      const pageOffset = page * 16;

      clearLedQueue();

      const messages: Array<[number, number]> = [];
      // Always clear all 16 button LEDs first
      for (let s = 0; s < 16; s++) {
        messages.push([NOCTURN_MIDI.buttonOutBase + s, 0]);
      }

      if (isShift) {
        // Light active page (B1..B4)
        messages.push([NOCTURN_MIDI.buttonOutBase + page, ledOnValue]);
        // Light Follow indicator (B8)
        if (followPlayheadRef.current) {
          messages.push([NOCTURN_MIDI.buttonOutBase + 7, ledOnValue]);
        }
        // Light active Length indicator (B14=16, B15=32, B16=64)
        const lenBtn = track.stepLength === 16 ? 13 : track.stepLength === 32 ? 14 : 15;
        messages.push([NOCTURN_MIDI.buttonOutBase + lenBtn, ledOnValue]);
        // Speed Dial LED ring shows 16 / 32 / 64
        messages.push([NOCTURN_MIDI.speedDialOut, lengthToDialVal(track.stepLength)]);
      } else {
        // Light ONLY active steps in the visible 16-step page
        for (let s = 0; s < 16; s++) {
          if (track.steps[pageOffset + s]) {
            messages.push([NOCTURN_MIDI.buttonOutBase + s, ledOnValue]);
          }
        }
        // Update Speed Dial LED ring to active attribute
        const dialLed = Math.round((attrIdx / (KNOB_ATTRIBUTES.length - 1)) * 127);
        messages.push([NOCTURN_MIDI.speedDialOut, dialLed]);
      }

      // Always keep K1-K8 rings synced to current attribute
      for (let k = 0; k < 8; k++) {
        messages.push([NOCTURN_MIDI.knobOutBase + k, allTracks[k].params[attr.key]]);
      }

      if (paceMs <= 0) {
        for (const [cc, val] of messages) {
          sendMidiCc(cc, val, midiOutChannel);
        }
      } else {
        messages.forEach(([cc, val], i) => {
          const timerId = window.setTimeout(() => {
            sendMidiCc(cc, val, midiOutChannel);
          }, i * paceMs);
          ledQueueTimersRef.current.push(timerId);
        });
      }

      if (logSummary) {
        const portName =
          midiOutputsRef.current.find((o) => o.id === selectedOutputIdRef.current)?.name ??
          'no MIDI port';
        const label = isShift
          ? `SHIFT LEDs K${sampleIdx + 1} (P${page + 1} · ${track.stepLength}st → ${portName})`
          : `Clear+Sync K${sampleIdx + 1} P${page + 1} [${pageOffset + 1}–${pageOffset + 16}] → ${portName}`;
        pushLog('OUT', undefined, label, track.stepLength, undefined, NOCTURN_MIDI.buttonOutBase, midiOutChannel);
      }
    },
    [clearLedQueue, pushLog, sendMidiCc]
  );

  // Sample-accurate Web Audio lookahead scheduler supporting polymetric 16 / 32 / 64 step lanes
  useEffect(() => {
    if (!isPlaying) {
      for (const id of visualTimersRef.current) window.clearTimeout(id);
      visualTimersRef.current = [];
      for (let i = 0; i < gateRestoreTimersRef.current.length; i++) {
        const id = gateRestoreTimersRef.current[i];
        if (id !== null) window.clearTimeout(id);
        gateRestoreTimersRef.current[i] = null;
      }
      if (dialRestoreTimerRef.current !== null) {
        window.clearTimeout(dialRestoreTimerRef.current);
        dialRestoreTimerRef.current = null;
      }
      setCurrentStep(-1);

      if (selectedOutputIdRef.current && !shiftActiveRef.current) {
        const t = tracksRef.current[selectedSampleRef.current];
        const { ledOnValue, midiOutChannel } = chaseSettingsRef.current;
        const pageOffset = activePageRef.current * 16;
        if (t) {
          for (let s = 0; s < 16; s++) {
            sendMidiCc(
              NOCTURN_MIDI.buttonOutBase + s,
              t.steps[pageOffset + s] ? ledOnValue : 0,
              midiOutChannel
            );
          }
        }
        const dialLed = Math.round(
          (selectedAttrIndexRef.current / (KNOB_ATTRIBUTES.length - 1)) * 127
        );
        sendMidiCc(NOCTURN_MIDI.speedDialOut, dialLed, midiOutChannel);
      }
      return;
    }

    const ctx = drumEngine.unlock();
    drumEngine.setBpm(bpmRef.current);

    let nextNoteTime = ctx.currentTime + 0.04;
    let globalStep = 0; // wraps modulo 64 (LCM of 16, 32, 64)
    const scheduleAheadSec = 0.11;
    const lookaheadMs = 25;

    const scheduleStep = (stepIdx: number, noteTimeSec: number, stepDurSec: number) => {
      const allTracks = tracksRef.current;
      // 1. Trigger each track modulo its own stepLength (16, 32, or 64)
      for (const track of allTracks) {
        const localIdx = stepIdx % track.stepLength;
        if (!track.muted && track.steps[localIdx]) {
          drumEngine.triggerAt(
            track,
            noteTimeSec,
            track.velocities[localIdx] ?? DEFAULT_STEP_VELOCITY
          );
        }
      }

      // 2. Synchronized UI playhead + page auto-follow + Nocturn hardware running light
      const delayMs = Math.max(0, (noteTimeSec - ctx.currentTime) * 1000);
      const visualId = window.setTimeout(() => {
        if (!isPlayingRef.current) return;
        setCurrentStep(stepIdx);

        const activeTrack = tracksRef.current[selectedSampleRef.current];
        if (!activeTrack || shiftActiveRef.current) return;

        const trackStep = stepIdx % activeTrack.stepLength;
        const playingPage = Math.floor(trackStep / 16);

        // Auto-follow playhead across pages 1 -> 2 -> 3 -> 4 and reload Nocturn LEDs
        if (followPlayheadRef.current && playingPage !== activePageRef.current) {
          activePageRef.current = playingPage;
          setActivePage(playingPage);
          syncHardwareLeds(
            selectedSampleRef.current,
            selectedAttrIndexRef.current,
            tracksRef.current,
            false,
            playingPage,
            false
          );
        }

        const viewOffset = activePageRef.current * 16;
        const isVisibleOnPage = trackStep >= viewOffset && trackStep < viewOffset + 16;
        const chase = chaseSettingsRef.current;

        if (isVisibleOnPage && chase.mode !== 'off' && selectedOutputIdRef.current) {
          const localBtn = trackStep - viewOffset;
          const isCurrentOn = activeTrack.steps[trackStep];
          const shouldBlink =
            chase.mode === 'glowTrail' ||
            chase.mode === 'invert' ||
            chase.mode === 'pulseOn' ||
            (chase.mode === 'offOnly' && !isCurrentOn);

          if (shouldBlink) {
            const existingBtnTimer = gateRestoreTimersRef.current[localBtn];
            if (existingBtnTimer !== null) {
              window.clearTimeout(existingBtnTimer);
              gateRestoreTimersRef.current[localBtn] = null;
            }

            const blinkVal =
              chase.mode === 'pulseOn' || chase.mode === 'glowTrail'
                ? chase.ledOnValue
                : isCurrentOn
                  ? 0
                  : chase.ledOnValue;
            sendMidiCc(NOCTURN_MIDI.buttonOutBase + localBtn, blinkVal, chase.midiOutChannel);

            // glowTrail holds each step slightly past the next step so two adjacent hardware LEDs overlap smoothly
            const trailBoost = chase.mode === 'glowTrail' ? 1.55 : 1;
            const gateMs = Math.max(
              24,
              Math.min(620, stepDurSec * 1000 * (chase.gatePercent / 100) * trailBoost)
            );
            const restoreId = window.setTimeout(() => {
              gateRestoreTimersRef.current[localBtn] = null;
              const latestTrack = tracksRef.current[selectedSampleRef.current];
              if (!latestTrack || shiftActiveRef.current) return;
              const latestChase = chaseSettingsRef.current;
              const latestOffset = activePageRef.current * 16;
              sendMidiCc(
                NOCTURN_MIDI.buttonOutBase + localBtn,
                latestTrack.steps[latestOffset + localBtn] ? latestChase.ledOnValue : 0,
                latestChase.midiOutChannel
              );
            }, gateMs);
            gateRestoreTimersRef.current[localBtn] = restoreId;
          }
        }

        // Physical Speed Dial LED collar beat pulse (CC 80) — lightweight 2-CC pulse per quarter note
        if (chase.beatRingPulse && stepIdx % 4 === 0 && selectedOutputIdRef.current) {
          if (dialRestoreTimerRef.current !== null) {
            window.clearTimeout(dialRestoreTimerRef.current);
            dialRestoreTimerRef.current = null;
          }
          const isDownbeat = stepIdx % 16 === 0;
          const baseDialLed = Math.round(
            (selectedAttrIndexRef.current / (KNOB_ATTRIBUTES.length - 1)) * 127
          );
          const pulseTarget = isDownbeat
            ? baseDialLed > 96
              ? 0
              : 127
            : baseDialLed > 82
              ? Math.max(0, baseDialLed - 44)
              : Math.min(127, baseDialLed + 44);

          sendMidiCc(NOCTURN_MIDI.speedDialOut, pulseTarget, chase.midiOutChannel);
          const pulseHoldMs = Math.max(48, Math.min(240, stepDurSec * 1000 * 0.72));
          dialRestoreTimerRef.current = window.setTimeout(() => {
            dialRestoreTimerRef.current = null;
            if (shiftActiveRef.current) return;
            const latestAttrLed = Math.round(
              (selectedAttrIndexRef.current / (KNOB_ATTRIBUTES.length - 1)) * 127
            );
            sendMidiCc(NOCTURN_MIDI.speedDialOut, latestAttrLed, chaseSettingsRef.current.midiOutChannel);
          }, pulseHoldMs);
        }
      }, delayMs);

      visualTimersRef.current.push(visualId);
      if (visualTimersRef.current.length > 32) {
        visualTimersRef.current.shift();
      }
    };

    const intervalId = window.setInterval(() => {
      while (nextNoteTime < ctx.currentTime + scheduleAheadSec) {
        const sixteenthSec = 60 / Math.max(40, bpmRef.current) / 4;
        const swingRatio = swingRef.current / 100;
        const isEven = globalStep % 2 === 0;
        const stepDurSec = Math.max(
          0.04,
          isEven
            ? sixteenthSec * (1 + swingRatio * 0.5)
            : sixteenthSec * (1 - swingRatio * 0.5)
        );
        scheduleStep(globalStep, nextNoteTime, stepDurSec);
        nextNoteTime += stepDurSec;
        globalStep = (globalStep + 1) % MAX_STEPS;
      }
    }, lookaheadMs);

    return () => {
      window.clearInterval(intervalId);
      for (const id of visualTimersRef.current) window.clearTimeout(id);
      visualTimersRef.current = [];
      for (let i = 0; i < gateRestoreTimersRef.current.length; i++) {
        const id = gateRestoreTimersRef.current[i];
        if (id !== null) window.clearTimeout(id);
        gateRestoreTimersRef.current[i] = null;
      }
      if (dialRestoreTimerRef.current !== null) {
        window.clearTimeout(dialRestoreTimerRef.current);
        dialRestoreTimerRef.current = null;
      }
    };
  }, [isPlaying, sendMidiCc, syncHardwareLeds]);

  // Spacebar transport shortcut
  useEffect(() => {
    const onKeyDown = (e: KeyboardEvent) => {
      if (e.code !== 'Space') return;
      const tag = (e.target as HTMLElement | null)?.tagName;
      if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT' || tag === 'BUTTON') return;
      e.preventDefault();
      drumEngine.unlock();
      setIsPlaying((prev) => !prev);
    };
    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, []);

  const handleSelectPage = useCallback(
    (page: number) => {
      const track = tracksRef.current[selectedSampleRef.current];
      const maxPage = track ? track.stepLength / 16 - 1 : 0;
      const clamped = Math.max(0, Math.min(maxPage, page));
      activePageRef.current = clamped;
      setActivePage(clamped);
      syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, tracksRef.current, true, clamped);
    },
    [syncHardwareLeds]
  );

  // Set length (16 | 32 | 64) for one sample lane; smartly tiles lower bar if upper section is empty
  const handleSetTrackLength = useCallback(
    (trackIndex: number, nextLength: StepLength) => {
      const updatedTracks = tracksRef.current.map((track) => {
        if (track.index !== trackIndex) return track;
        const nextSteps = [...track.steps];
        const nextVels = [...track.velocities];

        if (nextLength > track.stepLength) {
          const upperHasNotes = nextSteps.slice(track.stepLength, nextLength).some(Boolean);
          if (!upperHasNotes) {
            for (let i = track.stepLength; i < nextLength; i++) {
              nextSteps[i] = nextSteps[i % track.stepLength];
              nextVels[i] = nextVels[i % track.stepLength];
            }
          }
        }

        return { ...track, stepLength: nextLength, steps: nextSteps, velocities: nextVels };
      });
      tracksRef.current = updatedTracks;
      setTracks(updatedTracks);

      const maxPage = nextLength / 16 - 1;
      const nextPage = Math.min(activePageRef.current, maxPage);
      activePageRef.current = nextPage;
      setActivePage(nextPage);

      sendAndLogMidiOut(
        NOCTURN_MIDI.speedDialOut,
        lengthToDialVal(nextLength),
        `K${trackIndex + 1} len ${nextLength}`,
        findControl('speedDial')
      );
      syncHardwareLeds(
        selectedSampleRef.current,
        selectedAttrIndexRef.current,
        updatedTracks,
        true,
        nextPage
      );
    },
    [findControl, sendAndLogMidiOut, syncHardwareLeds]
  );

  const handleSetAllTracksLength = useCallback(
    (nextLength: StepLength) => {
      const updatedTracks = tracksRef.current.map((track) => {
        const nextSteps = [...track.steps];
        const nextVels = [...track.velocities];
        if (nextLength > track.stepLength) {
          const upperHasNotes = nextSteps.slice(track.stepLength, nextLength).some(Boolean);
          if (!upperHasNotes) {
            for (let i = track.stepLength; i < nextLength; i++) {
              nextSteps[i] = nextSteps[i % track.stepLength];
              nextVels[i] = nextVels[i % track.stepLength];
            }
          }
        }
        return { ...track, stepLength: nextLength, steps: nextSteps, velocities: nextVels };
      });
      tracksRef.current = updatedTracks;
      setTracks(updatedTracks);

      const maxPage = nextLength / 16 - 1;
      const nextPage = Math.min(activePageRef.current, maxPage);
      activePageRef.current = nextPage;
      setActivePage(nextPage);
      syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, updatedTracks, true, nextPage);
      setMidiNotice(`Set all 8 sample lanes to ${nextLength} steps.`);
    },
    [syncHardwareLeds]
  );

  const handleCopyPageToNext = useCallback(
    (trackIndex: number, fromPage: number) => {
      const track = tracksRef.current[trackIndex];
      if (!track) return;
      const pageCount = track.stepLength / 16;
      if (pageCount <= 1) return;
      const toPage = (fromPage + 1) % pageCount;
      const srcStart = fromPage * 16;
      const dstStart = toPage * 16;

      const updatedTracks = tracksRef.current.map((t) => {
        if (t.index !== trackIndex) return t;
        const nextSteps = [...t.steps];
        const nextVels = [...t.velocities];
        for (let i = 0; i < 16; i++) {
          nextSteps[dstStart + i] = nextSteps[srcStart + i];
          nextVels[dstStart + i] = nextVels[srcStart + i];
        }
        return { ...t, steps: nextSteps, velocities: nextVels };
      });
      tracksRef.current = updatedTracks;
      setTracks(updatedTracks);
      activePageRef.current = toPage;
      setActivePage(toPage);
      syncHardwareLeds(trackIndex, selectedAttrIndexRef.current, updatedTracks, true, toPage);
    },
    [syncHardwareLeds]
  );

  const handleToggleFollowPlayhead = useCallback(() => {
    const next = !followPlayheadRef.current;
    followPlayheadRef.current = next;
    setFollowPlayhead(next);
    if (shiftActiveRef.current) {
      syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, tracksRef.current, false);
    }
  }, [syncHardwareLeds]);

  const handleToggleShift = useCallback(() => {
    const next = !shiftActiveRef.current;
    shiftActiveRef.current = next;
    setShiftActive(next);
    syncHardwareLeds(
      selectedSampleRef.current,
      selectedAttrIndexRef.current,
      tracksRef.current,
      true,
      activePageRef.current,
      next
    );
  }, [syncHardwareLeds]);

  const handleSelectSample = useCallback(
    (index: number, triggerSound = false) => {
      if (selectedSampleRef.current !== index) {
        selectedSampleRef.current = index;
        setSelectedSample(index);
      }
      const track = tracksRef.current[index];
      if (track) {
        const clampedPage = Math.min(activePageRef.current, track.stepLength / 16 - 1);
        if (clampedPage !== activePageRef.current) {
          activePageRef.current = clampedPage;
          setActivePage(clampedPage);
        }
        syncHardwareLeds(index, selectedAttrIndexRef.current, tracksRef.current, true, clampedPage);
        if (triggerSound) {
          drumEngine.trigger(track, 0, 108);
        }
      }
    },
    [syncHardwareLeds]
  );

  const handleTogglePlay = useCallback(() => {
    drumEngine.unlock();
    setIsPlaying((prev) => !prev);
  }, []);

  const handleToggleStep = useCallback(
    (trackIndex: number, globalStepIndex: number) => {
      const nextTracks = tracksRef.current.map((track) => {
        if (track.index !== trackIndex) return track;
        if (globalStepIndex >= track.stepLength) return track;
        const nextSteps = track.steps.map((val, i) => (i === globalStepIndex ? !val : val));
        return { ...track, steps: nextSteps };
      });
      tracksRef.current = nextTracks;
      setTracks(nextTracks);

      const isOn = nextTracks[trackIndex]?.steps[globalStepIndex] ?? false;
      const ledVal = isOn ? chaseSettingsRef.current.ledOnValue : 0;
      const localBtn = globalStepIndex % 16;
      const pageOfStep = Math.floor(globalStepIndex / 16);
      const ctrl = findControl(`button${localBtn}`);
      pushLog('IN', ctrl, `step${globalStepIndex + 1}`, ledVal, undefined, NOCTURN_MIDI.buttonInBase + localBtn);

      if (
        trackIndex === selectedSampleRef.current &&
        pageOfStep === activePageRef.current &&
        !shiftActiveRef.current
      ) {
        sendAndLogMidiOut(
          NOCTURN_MIDI.buttonOutBase + localBtn,
          ledVal,
          `step${globalStepIndex + 1} LED`,
          ctrl
        );
      }
    },
    [findControl, pushLog, sendAndLogMidiOut]
  );

  const handleVelocityChange = useCallback(
    (trackIndex: number, globalStepIndex: number, velocity: number) => {
      const clamped = Math.max(12, Math.min(127, Math.round(velocity)));
      setTracks((prev) =>
        prev.map((track) => {
          if (track.index !== trackIndex) return track;
          if (track.velocities[globalStepIndex] === clamped) return track;
          const nextVelocities = track.velocities.map((v, i) => (i === globalStepIndex ? clamped : v));
          return { ...track, velocities: nextVelocities };
        })
      );
    },
    []
  );

  const handleKnobParamChange = useCallback(
    (trackIndex: number, attr: KnobAttribute, value: number, delta: number) => {
      const clamped = Math.max(0, Math.min(127, value));
      const updatedTracks = tracksRef.current.map((track) =>
        track.index === trackIndex
          ? { ...track, params: { ...track.params, [attr]: clamped } }
          : track
      );
      tracksRef.current = updatedTracks;
      setTracks(updatedTracks);

      const ctrl = findControl(`knob${trackIndex}`);
      sendMidiCc(NOCTURN_MIDI.knobOutBase + trackIndex, clamped);
      pushLog('IN', ctrl, `knob${trackIndex}`, clamped, delta);
      pushLog(
        'OUT',
        ctrl,
        `knob${trackIndex} LED`,
        clamped,
        undefined,
        NOCTURN_MIDI.knobOutBase + trackIndex,
        chaseSettingsRef.current.midiOutChannel
      );

      if (
        chaseSettingsRef.current.autoSelectOnKnobTurn &&
        selectedSampleRef.current !== trackIndex
      ) {
        selectedSampleRef.current = trackIndex;
        setSelectedSample(trackIndex);
        const clampedPage = Math.min(
          activePageRef.current,
          updatedTracks[trackIndex].stepLength / 16 - 1
        );
        if (clampedPage !== activePageRef.current) {
          activePageRef.current = clampedPage;
          setActivePage(clampedPage);
        }
        syncHardwareLeds(trackIndex, selectedAttrIndexRef.current, updatedTracks, true, clampedPage);
      }
    },
    [findControl, pushLog, sendMidiCc, syncHardwareLeds]
  );

  const handleSequencerXfader = useCallback(
    (val: number) => {
      const clamped = Math.max(0, Math.min(255, Math.round(val)));
      setXfaderValue(clamped);
      const target = xfaderTargetRef.current;
      if (target === 'swing') {
        setSwing(Math.round((clamped / 255) * 65));
      } else if (target === 'masterVolume') {
        drumEngine.setMasterVolume(clamped / 255);
      } else {
        drumEngine.setFxReturn(clamped / 255);
      }
      pushLog('IN', findControl('xfader'), 'xfader', clamped);
    },
    [findControl, pushLog]
  );

  const handleTestLedSweep = useCallback(() => {
    if (sweepTimerRef.current !== null) {
      window.clearTimeout(sweepTimerRef.current);
      sweepTimerRef.current = null;
    }
    clearLedQueue();

    for (let s = 0; s < 16; s++) {
      sendMidiCc(NOCTURN_MIDI.buttonOutBase + s, 0);
    }

    let step = 0;
    const runSweep = () => {
      const chase = chaseSettingsRef.current;
      if (step > 0) {
        sendMidiCc(NOCTURN_MIDI.buttonOutBase + (step - 1), 0, chase.midiOutChannel);
      }
      if (step >= 16) {
        setSweepStep(-1);
        sweepTimerRef.current = null;
        syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, tracksRef.current, true);
        return;
      }

      setSweepStep(step);
      sendAndLogMidiOut(
        NOCTURN_MIDI.buttonOutBase + step,
        chase.ledOnValue,
        `LED sweep step ${step + 1}`,
        findControl(`button${step}`)
      );
      step += 1;
      sweepTimerRef.current = window.setTimeout(runSweep, 80);
    };

    sweepTimerRef.current = window.setTimeout(runSweep, 20);
  }, [clearLedQueue, findControl, sendAndLogMidiOut, sendMidiCc, syncHardwareLeds]);

  const handleSavePattern = useCallback(
    (name: string, projectTitle: string) => {
      const cleanProject = projectTitle.trim();
      const entry: SavedPattern = {
        id: `pat-${Date.now()}`,
        name,
        projectTitle: cleanProject,
        savedAt: new Date().toISOString(),
        bpm,
        swing,
        tracks: tracksRef.current.map((t) => ({
          index: t.index,
          muted: t.muted,
          stepLength: t.stepLength,
          steps: [...t.steps],
          velocities: [...t.velocities],
          params: { ...t.params },
        })),
      };
      setSavedPatterns((prev) => [entry, ...prev]);
      setMidiNotice(
        cleanProject
          ? `Saved pattern "${name}" (Project: ${cleanProject}) locally.`
          : `Saved pattern "${name}" locally.`
      );
    },
    [bpm, swing]
  );

  const handleLoadSavedPattern = useCallback(
    (id: string) => {
      const found = savedPatterns.find((p) => p.id === id);
      if (!found) return;
      setBpm(found.bpm);
      setSwing(found.swing);
      const nextTracks = tracksRef.current.map((track) => {
        const saved = found.tracks.find((st) => st.index === track.index);
        if (!saved) return track;
        const len: StepLength =
          saved.stepLength === 32 || saved.stepLength === 64 ? saved.stepLength : 16;
        const steps64 = expandTo64Steps(saved.steps, true);
        const vels64 = expandTo64Velocities(saved.velocities ?? [], steps64);
        return {
          ...track,
          muted: saved.muted,
          stepLength: len,
          steps: steps64,
          velocities: vels64,
          params: {
            ...track.params,
            ...saved.params,
            pitch: typeof saved.params?.pitch === 'number' ? saved.params.pitch : 64,
          },
        };
      });
      tracksRef.current = nextTracks;
      setTracks(nextTracks);
      const maxPage = nextTracks[selectedSampleRef.current].stepLength / 16 - 1;
      const nextPage = Math.min(activePageRef.current, maxPage);
      activePageRef.current = nextPage;
      setActivePage(nextPage);
      syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, nextTracks, true, nextPage);
      setMidiNotice(`Loaded pattern "${found.name}".`);
    },
    [savedPatterns, syncHardwareLeds]
  );

  const handleDeleteSavedPattern = useCallback((id: string) => {
    setSavedPatterns((prev) => prev.filter((p) => p.id !== id));
  }, []);

  const handleImportPatterns = useCallback(async (file: File) => {
    try {
      const text = await file.text();
      const parsed = JSON.parse(text);
      if (!Array.isArray(parsed)) {
        setMidiNotice('Invalid pattern bank file: expected a JSON array of patterns.');
        return;
      }
      const valid = (parsed.filter(
        (item) => item && typeof item.name === 'string' && Array.isArray(item.tracks)
      ) as SavedPattern[]).map((pat) => ({
        ...pat,
        projectTitle: typeof pat.projectTitle === 'string' ? pat.projectTitle : '',
        tracks: pat.tracks.map((t) => ({
          ...t,
          params: {
            ...t.params,
            pitch: typeof t.params?.pitch === 'number' ? t.params.pitch : 64,
          },
        })),
      }));
      if (valid.length === 0) {
        setMidiNotice('No valid patterns found in the selected file.');
        return;
      }
      setSavedPatterns((prev) => [...valid, ...prev]);
      setMidiNotice(`Imported ${valid.length} pattern${valid.length === 1 ? '' : 's'} from "${file.name}".`);
    } catch {
      setMidiNotice(`Could not parse "${file.name}" as JSON.`);
    }
  }, []);

  const handleConnectMidi = async () => {
    if (!midiSupported) {
      setMidiNotice('Web MIDI is unavailable in this browser. The software sequencer and audio engine still work normally.');
      return;
    }
    try {
      const access = await navigator.requestMIDIAccess({ sysex: false });
      const outputs = Array.from(access.outputs.values());
      setMidiOutputs(outputs);

      const preferredOut =
        outputs.find((o) => /autocrap|nocturn/i.test(o.name ?? '')) ?? outputs[0];

      if (preferredOut) {
        selectedOutputIdRef.current = preferredOut.id;
        setSelectedOutputId(preferredOut.id);
        setMidiNotice(null);
        syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, tracksRef.current, true);
      } else {
        setMidiNotice('No hardware or virtual MIDI output ports detected. Start autocrap first to expose the virtual "autocrap" port.');
      }

      access.inputs.forEach((input) => {
        input.onmidimessage = (event) => {
          const data = event.data;
          if (!data || data.length < 3) return;
          const [status, num, val] = data;
          const msgType = status & 0xf0;
          if (msgType !== 0xb0) return;

          const inCh = (status & 0x0f) + 1;
          setDetectedMidiInfo(`Ch ${inCh} (${formatHexByte(status)}) · CC ${num} = ${val}`);
          if (
            chaseSettingsRef.current.autoDetectChannel &&
            chaseSettingsRef.current.midiOutChannel !== inCh
          ) {
            const nextSettings = { ...chaseSettingsRef.current, midiOutChannel: inCh };
            chaseSettingsRef.current = nextSettings;
            setChaseSettings(nextSettings);
          }

          const matchingOut = midiOutputsRef.current.find(
            (o) => o.name && input.name && o.name === input.name
          );
          if (matchingOut && selectedOutputIdRef.current !== matchingOut.id) {
            selectedOutputIdRef.current = matchingOut.id;
            setSelectedOutputId(matchingOut.id);
          }

          // 1. K1-K8 Encoders (CC 64..71)
          if (num >= NOCTURN_MIDI.knobInBase && num < NOCTURN_MIDI.knobInBase + 8) {
            const idx = num - NOCTURN_MIDI.knobInBase;
            const attr = KNOB_ATTRIBUTES[selectedAttrIndexRef.current].key;
            const updatedTracks = tracksRef.current.map((track) =>
              track.index === idx
                ? { ...track, params: { ...track.params, [attr]: val } }
                : track
            );
            tracksRef.current = updatedTracks;
            setTracks(updatedTracks);

            const ctrl = findControl(`knob${idx}`);
            pushLog('IN', ctrl, `knob${idx}`, val, undefined, num, inCh);
            sendAndLogMidiOut(NOCTURN_MIDI.knobOutBase + idx, val, `knob${idx} LED`, ctrl);

            if (
              chaseSettingsRef.current.autoSelectOnKnobTurn &&
              selectedSampleRef.current !== idx
            ) {
              selectedSampleRef.current = idx;
              setSelectedSample(idx);
              const clampedPage = Math.min(
                activePageRef.current,
                updatedTracks[idx].stepLength / 16 - 1
              );
              if (clampedPage !== activePageRef.current) {
                activePageRef.current = clampedPage;
                setActivePage(clampedPage);
              }
              syncHardwareLeds(idx, selectedAttrIndexRef.current, updatedTracks, true, clampedPage);
            }
            return;
          }

          // 2. K1-K8 Touch sensors (CC 95..102)
          if (num >= NOCTURN_MIDI.knobTouchBase && num < NOCTURN_MIDI.knobTouchBase + 8) {
            const idx = num - NOCTURN_MIDI.knobTouchBase;
            const isTouched = val >= 64;
            if (isTouched && selectedSampleRef.current !== idx) {
              selectedSampleRef.current = idx;
              setSelectedSample(idx);
              const t = tracksRef.current[idx];
              const clampedPage = t ? Math.min(activePageRef.current, t.stepLength / 16 - 1) : 0;
              activePageRef.current = clampedPage;
              setActivePage(clampedPage);
              syncHardwareLeds(idx, selectedAttrIndexRef.current, tracksRef.current, true, clampedPage);
              if (t && !isPlayingRef.current) drumEngine.trigger(t, 0, 108);
            }
            pushLog('IN', findControl(`knob${idx}Touch`), `knob${idx}Touch`, val, undefined, num, inCh);
            return;
          }

          // 3. 16 Buttons B1-B16 (CC 112..127) — SHIFT overlay or toggle step on current page
          if (num >= NOCTURN_MIDI.buttonInBase && num < NOCTURN_MIDI.buttonInBase + 16) {
            const localBtn = num - NOCTURN_MIDI.buttonInBase;

            if (shiftActiveRef.current) {
              shiftActionUsedRef.current = true;
              if (localBtn < 4) {
                handleSelectPage(localBtn);
              } else if (localBtn === 7) {
                handleToggleFollowPlayhead();
              } else if (localBtn === 13) {
                handleSetTrackLength(selectedSampleRef.current, 16);
              } else if (localBtn === 14) {
                handleSetTrackLength(selectedSampleRef.current, 32);
              } else if (localBtn === 15) {
                handleSetTrackLength(selectedSampleRef.current, 64);
              }
              pushLog('IN', findControl(`button${localBtn}`), `SHIFT+B${localBtn + 1}`, val, undefined, num, inCh);
              return;
            }

            const activeSample = selectedSampleRef.current;
            const globalIdx = activePageRef.current * 16 + localBtn;
            const ctrl = findControl(`button${localBtn}`);
            let nextLed = 0;

            const updatedTracks = tracksRef.current.map((track) => {
              if (track.index !== activeSample || globalIdx >= track.stepLength) return track;
              const nextSteps = [...track.steps];
              nextSteps[globalIdx] = !nextSteps[globalIdx];
              nextLed = nextSteps[globalIdx] ? chaseSettingsRef.current.ledOnValue : 0;
              return { ...track, steps: nextSteps };
            });
            tracksRef.current = updatedTracks;
            setTracks(updatedTracks);

            pushLog('IN', ctrl, `step${globalIdx + 1}`, val, undefined, num, inCh);
            sendAndLogMidiOut(
              NOCTURN_MIDI.buttonOutBase + localBtn,
              nextLed,
              `step${globalIdx + 1} LED`,
              ctrl
            );
            return;
          }

          // 4. Speed Dial Encoder (CC 74) — In SHIFT mode: 16 / 32 / 64 steps; normal: 9 attributes
          if (num === NOCTURN_MIDI.speedDialIn) {
            setSpeedDialValue(val);
            const ctrl = findControl('speedDial');

            if (shiftActiveRef.current) {
              shiftActionUsedRef.current = true;
              const nextLen = dialValToLength(val);
              if (nextLen !== tracksRef.current[selectedSampleRef.current]?.stepLength) {
                handleSetTrackLength(selectedSampleRef.current, nextLen);
              }
              pushLog('IN', ctrl, `SHIFT speedDial (${nextLen}st)`, val, undefined, num, inCh);
              return;
            }

            const attrIdx = Math.min(
              KNOB_ATTRIBUTES.length - 1,
              Math.floor((val / 128) * KNOB_ATTRIBUTES.length)
            );
            const changed = attrIdx !== selectedAttrIndexRef.current;
            selectedAttrIndexRef.current = attrIdx;
            setSelectedAttrIndex(attrIdx);
            pushLog('IN', ctrl, 'speedDial', val, undefined, num, inCh);
            const dialLed = Math.round((attrIdx / (KNOB_ATTRIBUTES.length - 1)) * 127);
            sendAndLogMidiOut(NOCTURN_MIDI.speedDialOut, dialLed, 'speedDial LED', ctrl);
            if (changed) {
              syncHardwareLeds(selectedSampleRef.current, attrIdx, tracksRef.current, true);
            }
            return;
          }

          // 5. Speed Dial Push Button (CC 81) — Quick Tap: Play/Stop · Hold: SHIFT
          if (num === NOCTURN_MIDI.speedDialButtonIn) {
            const pressed = val >= 64;
            setSpeedDialButton(pressed);
            if (pressed) {
              shiftPressTimeRef.current = Date.now();
              shiftActionUsedRef.current = false;
              shiftActiveRef.current = true;
              setShiftActive(true);
              syncHardwareLeds(
                selectedSampleRef.current,
                selectedAttrIndexRef.current,
                tracksRef.current,
                true,
                activePageRef.current,
                true
              );
            } else {
              const heldMs = Date.now() - shiftPressTimeRef.current;
              const usedShift = shiftActionUsedRef.current;
              shiftActiveRef.current = false;
              setShiftActive(false);
              syncHardwareLeds(
                selectedSampleRef.current,
                selectedAttrIndexRef.current,
                tracksRef.current,
                false,
                activePageRef.current,
                false
              );
              if (heldMs < 260 && !usedShift) {
                drumEngine.unlock();
                setIsPlaying((prev) => !prev);
              }
            }
            pushLog('IN', findControl('speedDialButton'), 'speedDialButton', val, undefined, num, inCh);
            return;
          }

          // 6. Crossfader 8-bit sequence [72, 73]
          if (num === NOCTURN_MIDI.xfaderCoarseIn) {
            xfaderCoarseRef.current = val;
            handleSequencerXfader(val * 2);
            return;
          }
          if (num === NOCTURN_MIDI.xfaderFineIn) {
            const combined = Math.min(255, xfaderCoarseRef.current * 2 + (val >= 64 ? 1 : 0));
            handleSequencerXfader(combined);
          }
        };
      });
    } catch {
      setMidiNotice('MIDI access permission was blocked by the browser or iframe policy.');
    }
  };

  const handleSelectPreset = useCallback((key: PresetKey) => {
    const nextConfig = PRESET_CONFIGS[key].config;
    setPresetKey(key);
    setConfig(nextConfig);
    setConfigJson(JSON.stringify(nextConfig, null, 2));
    setConfigError(null);
    setPlistSettings((prev) => ({
      ...prev,
      configPath: `/path/to/bin/autocrap/config/${PRESET_CONFIGS[key].filename}`,
    }));
  }, []);

  const handleConfigJsonChange = useCallback((raw: string) => {
    setConfigJson(raw);
    try {
      const parsed = JSON.parse(raw) as AutocrapConfig;
      if (!parsed || !Array.isArray(parsed.mappings) || !parsed.interface) {
        setConfigError('Config must include "interface" and "mappings" array.');
        return;
      }
      setConfig(parsed);
      setConfigError(null);
    } catch (err) {
      setConfigError(err instanceof Error ? err.message : 'Unable to parse JSON.');
    }
  }, []);

  const handleSelectPatternPreset = useCallback(
    (id: string) => {
      const preset = PATTERN_PRESETS.find((p) => p.id === id);
      if (!preset) return;
      setPatternPresetId(id);
      setBpm(preset.bpm);
      setSwing(preset.swing);
      const nextTracks = tracksRef.current.map((track, idx) => {
        const base = preset.patterns[idx] ?? Array(16).fill(false);
        const steps64 = expandTo64Steps(base, true);
        const vels = base.map((on, sIdx) =>
          preset.velocities?.[idx]?.[sIdx] ?? (on && sIdx % 4 === 0 ? 114 : DEFAULT_STEP_VELOCITY)
        );
        return {
          ...track,
          steps: steps64,
          velocities: expandTo64Velocities(vels, steps64),
        };
      });
      tracksRef.current = nextTracks;
      setTracks(nextTracks);
      syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, nextTracks, true);
    },
    [syncHardwareLeds]
  );

  const handleLoadSampleFile = useCallback(async (trackIndex: number, file: File) => {
    try {
      const loadedName = await drumEngine.loadCustomSample(trackIndex, file);
      setTracks((prev) =>
        prev.map((track) =>
          track.index === trackIndex ? { ...track, customSampleName: loadedName } : track
        )
      );
      setMidiNotice(`Loaded custom sample "${loadedName}" into K${trackIndex + 1}.`);
    } catch {
      setMidiNotice(`Could not decode audio file "${file.name}". Please use WAV, MP3, or OGG.`);
    }
  }, []);

  const handleResetSampleFile = useCallback((trackIndex: number) => {
    drumEngine.clearCustomSample(trackIndex);
    setTracks((prev) =>
      prev.map((track) =>
        track.index === trackIndex ? { ...track, customSampleName: null } : track
      )
    );
  }, []);

  const handleSpeedDialSequencerChange = useCallback(
    (nextVal: number, delta: number) => {
      setSpeedDialValue(nextVal);
      const ctrl = findControl('speedDial');

      if (shiftActiveRef.current) {
        const nextLen = dialValToLength(nextVal);
        if (nextLen !== tracksRef.current[selectedSampleRef.current]?.stepLength) {
          handleSetTrackLength(selectedSampleRef.current, nextLen);
        }
        return;
      }

      const nextIdx = Math.min(
        KNOB_ATTRIBUTES.length - 1,
        Math.max(0, Math.round((nextVal / 127) * (KNOB_ATTRIBUTES.length - 1)))
      );
      pushLog('IN', ctrl, 'speedDial', nextVal, delta);
      const dialLed = Math.round((nextIdx / (KNOB_ATTRIBUTES.length - 1)) * 127);
      sendAndLogMidiOut(NOCTURN_MIDI.speedDialOut, dialLed, 'speedDial LED', ctrl);

      if (nextIdx !== selectedAttrIndexRef.current) {
        selectedAttrIndexRef.current = nextIdx;
        setSelectedAttrIndex(nextIdx);
        syncHardwareLeds(selectedSampleRef.current, nextIdx, tracksRef.current, true);
      }
    },
    [findControl, handleSetTrackLength, pushLog, sendAndLogMidiOut, syncHardwareLeds]
  );

  const handleSequencerSpeedDialButton = useCallback(
    (pressed: boolean) => {
      setSpeedDialButton(pressed);
      if (pressed) {
        shiftPressTimeRef.current = Date.now();
        shiftActionUsedRef.current = false;
        shiftActiveRef.current = true;
        setShiftActive(true);
        syncHardwareLeds(
          selectedSampleRef.current,
          selectedAttrIndexRef.current,
          tracksRef.current,
          true,
          activePageRef.current,
          true
        );
      } else {
        const heldMs = Date.now() - shiftPressTimeRef.current;
        const usedShift = shiftActionUsedRef.current;
        shiftActiveRef.current = false;
        setShiftActive(false);
        syncHardwareLeds(
          selectedSampleRef.current,
          selectedAttrIndexRef.current,
          tracksRef.current,
          false,
          activePageRef.current,
          false
        );
        if (heldMs < 260 && !usedShift) {
          handleTogglePlay();
        }
      }
      pushLog('IN', findControl('speedDialButton'), 'speedDialButton', pressed ? 127 : 0);
    },
    [findControl, handleTogglePlay, pushLog, syncHardwareLeds]
  );

  const handleSelectAttrIndex = useCallback(
    (idx: number) => {
      selectedAttrIndexRef.current = idx;
      setSelectedAttrIndex(idx);
      if (shiftActiveRef.current) {
        shiftActiveRef.current = false;
        setShiftActive(false);
      }
      const dialLed = Math.round((idx / (KNOB_ATTRIBUTES.length - 1)) * 127);
      sendAndLogMidiOut(
        NOCTURN_MIDI.speedDialOut,
        dialLed,
        'speedDial LED',
        findControl('speedDial')
      );
      syncHardwareLeds(selectedSampleRef.current, idx, tracksRef.current, true, activePageRef.current, false);
    },
    [findControl, sendAndLogMidiOut, syncHardwareLeds]
  );

  const handleToggleMute = useCallback((idx: number) => {
    setTracks((prev) =>
      prev.map((t) => (t.index === idx ? { ...t, muted: !t.muted } : t))
    );
  }, []);

  const handleClearTrack = useCallback(
    (idx: number) => {
      const nextTracks = tracksRef.current.map((t) =>
        t.index === idx ? { ...t, steps: Array(MAX_STEPS).fill(false) } : t
      );
      tracksRef.current = nextTracks;
      setTracks(nextTracks);
      if (idx === selectedSampleRef.current) {
        syncHardwareLeds(idx, selectedAttrIndexRef.current, nextTracks, true);
      }
    },
    [syncHardwareLeds]
  );

  const handleSyncAllLeds = useCallback(() => {
    syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, tracksRef.current, true);
  }, [syncHardwareLeds]);

  const handleAuditionSample = useCallback((idx: number) => {
    const t = tracksRef.current[idx];
    if (t) drumEngine.trigger(t, 0, 108);
  }, []);

  // Handlers for Virtual Controller tab
  const handleKnobChange = useCallback(
    (index: number, nextValue: number, delta: number) => {
      setKnobValues((prev) => prev.map((v, i) => (i === index ? nextValue : v)));
      pushLog('IN', findControl(`knob${index}`), `knob${index}`, nextValue, delta);
    },
    [findControl, pushLog]
  );

  const handleKnobTouch = useCallback(
    (index: number, touched: boolean) => {
      setKnobTouches((prev) => prev.map((t, i) => (i === index ? touched : t)));
      const ctrl = findControl(`knob${index}Touch`) ?? findControl(`knobTouch${index}`);
      pushLog('IN', ctrl, ctrl?.name ?? `knob${index}Touch`, touched ? 127 : 0);
    },
    [findControl, pushLog]
  );

  const handleButtonPress = useCallback(
    (index: number, pressed: boolean) => {
      const ctrl = findControl(`button${index}`);
      if (ctrl?.mode === 'Raw') {
        setButtonStates((prev) => prev.map((s, i) => (i === index ? pressed : s)));
        pushLog('IN', ctrl, `button${index}`, pressed ? 127 : 0);
        return;
      }
      if (!pressed) return;
      setButtonStates((prev) => {
        const next = !prev[index];
        pushLog('IN', ctrl, `button${index}`, next ? 127 : 0);
        return prev.map((s, i) => (i === index ? next : s));
      });
    },
    [findControl, pushLog]
  );

  const handleSpeedDialChange = useCallback(
    (nextValue: number, delta: number) => {
      setSpeedDialValue(nextValue);
      pushLog('IN', findControl('speedDial'), 'speedDial', nextValue, delta);
    },
    [findControl, pushLog]
  );

  const handleSpeedDialTouch = useCallback(
    (touched: boolean) => {
      setSpeedDialTouched(touched);
      const ctrl = findControl('speedDialTouch');
      if (ctrl) {
        pushLog('IN', ctrl, 'speedDialTouch', touched ? 127 : 0);
      }
    },
    [findControl, pushLog]
  );

  const handleSpeedDialButton = useCallback(
    (pressed: boolean) => {
      setSpeedDialButton(pressed);
      pushLog('IN', findControl('speedDialButton'), 'speedDialButton', pressed ? 127 : 0);
    },
    [findControl, pushLog]
  );

  const handleXfaderChange = useCallback(
    (nextValue: number) => {
      setXfaderValue(nextValue);
      pushLog('IN', findControl('xfader'), 'xfader', nextValue);
    },
    [findControl, pushLog]
  );

  const handleXfaderTouch = useCallback(
    (touched: boolean) => {
      setXfaderTouched(touched);
      pushLog('IN', findControl('xfaderTouch'), 'xfaderTouch', touched ? 127 : 0);
    },
    [findControl, pushLog]
  );

  const handleResetAll = useCallback(() => {
    setKnobValues(Array(8).fill(0));
    setButtonStates(Array(16).fill(false));
    setSpeedDialValue(0);
    setXfaderValue(0);
  }, []);

  const handleSimulateFeedback = useCallback(() => {
    const nextKnobs = Array.from({ length: 8 }, () => Math.floor(Math.random() * 128));
    const nextButtons = Array.from({ length: 16 }, () => Math.random() > 0.55);
    const nextSpeed = Math.floor(Math.random() * 128);
    setKnobValues(nextKnobs);
    setButtonStates(nextButtons);
    setSpeedDialValue(nextSpeed);

    pushLog('OUT', findControl('knob0'), 'knob0', nextKnobs[0]);
    pushLog('OUT', findControl('button0'), 'button0', nextButtons[0] ? 127 : 0);
    pushLog('OUT', findControl('speedDial'), 'speedDial', nextSpeed);
  }, [findControl, pushLog]);

  return (
    <div className="min-h-screen bg-zinc-950 text-zinc-100 flex flex-col">
      {/* Three-Zone Top Bar */}
      <header className="border-b border-zinc-800 bg-zinc-950/95 backdrop-blur sticky top-0 z-20">
        <div className="max-w-7xl mx-auto px-4 md:px-6 h-16 flex items-center justify-between gap-8">
          <button
            type="button"
            onClick={() => setAboutOpen(true)}
            title="About NOCTURN.sequencer — developer info & links"
            className="text-base font-semibold tracking-tight text-zinc-100 hover:text-amber-200 transition-colors whitespace-nowrap shrink-0 flex items-center gap-2 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-amber-400 rounded-md px-1 -mx-1"
          >
            <Sliders className="w-4 h-4 text-amber-400" />
            <span>NOCTURN.sequencer</span>
            <span className="font-mono text-xs font-medium text-amber-300">v{APP_VERSION}</span>
          </button>

          <nav className="flex items-center gap-5 overflow-x-auto text-sm font-medium">
            {([
              { id: 'sequencer', label: 'Sequencer', tip: '8-lane 64-step drum sequencer & sample synth' },
              { id: 'controller', label: 'Controller', tip: 'Virtual Novation Nocturn surface & MIDI/OSC tester' },
              { id: 'config', label: 'Config', tip: 'Edit autocrap JSON MIDI/OSC mapping presets' },
              { id: 'daemon', label: 'Daemon', tip: 'Generate macOS LaunchDaemon plist for autocrap' },
              { id: 'help', label: 'Help', tip: 'Interactive Novation Nocturn control guide & shortcuts' },
            ] as { id: TabKey; label: string; tip: string }[]).map((tab) => (
              <button
                key={tab.id}
                type="button"
                onClick={() => setActiveTab(tab.id)}
                title={tab.tip}
                className={`whitespace-nowrap shrink-0 py-1 border-b-2 transition-colors ${
                  activeTab === tab.id
                    ? 'border-amber-400 text-zinc-100'
                    : 'border-transparent text-zinc-400 hover:text-zinc-200'
                }`}
              >
                {tab.label}
              </button>
            ))}
          </nav>

          <div className="flex items-center shrink-0">
            {midiOutputs.length > 0 ? (
              <select
                value={selectedOutputId}
                onChange={(e) => {
                  const id = e.target.value;
                  selectedOutputIdRef.current = id;
                  setSelectedOutputId(id);
                  syncHardwareLeds(selectedSampleRef.current, selectedAttrIndexRef.current, tracksRef.current, true);
                }}
                aria-label="MIDI Output Port"
                title="Active MIDI output port for Novation Nocturn LED ring and button feedback"
                className="text-xs font-mono bg-zinc-900 border border-amber-400/50 rounded-lg px-3 py-2 text-amber-200 focus:outline-none max-w-[180px] truncate"
              >
                {midiOutputs.map((out) => (
                  <option key={out.id} value={out.id}>
                    {out.name ?? out.id}
                  </option>
                ))}
              </select>
            ) : (
              <button
                type="button"
                onClick={handleConnectMidi}
                title="Request Web MIDI access and connect to your Novation Nocturn / autocrap port"
                className="inline-flex items-center gap-1.5 text-xs font-medium px-4 py-2 rounded-lg bg-zinc-900 hover:bg-zinc-800 border border-zinc-700 text-zinc-100 transition-colors whitespace-nowrap shrink-0"
              >
                <Radio className="w-3.5 h-3.5 text-amber-400" />
                Connect MIDI
              </button>
            )}
          </div>
        </div>
      </header>

      {/* Main Content */}
      <main className="max-w-7xl w-full mx-auto px-4 md:px-6 py-5 space-y-5 flex-1">
        {midiNotice && (
          <div className="text-xs px-4 py-2.5 rounded-lg bg-zinc-900 border border-zinc-700 text-zinc-200 flex items-center justify-between gap-3">
            <span>{midiNotice}</span>
            <button
              type="button"
              onClick={() => setMidiNotice(null)}
              className="text-zinc-400 hover:text-zinc-100 shrink-0"
            >
              Dismiss
            </button>
          </div>
        )}

        {activeTab === 'sequencer' && (
          <>
            <StepSequencerTab
              tracks={tracks}
              selectedSample={selectedSample}
              selectedAttrIndex={selectedAttrIndex}
              activePage={activePage}
              followPlayhead={followPlayhead}
              shiftActive={shiftActive}
              isPlaying={isPlaying}
              currentStep={currentStep}
              sweepStep={sweepStep}
              bpm={bpm}
              swing={swing}
              xfaderValue={xfaderValue}
              xfaderTarget={xfaderTarget}
              presetId={patternPresetId}
              chaseSettings={chaseSettings}
              savedPatterns={savedPatterns}
              hasMidiOutput={midiOutputs.length > 0}
              detectedMidiInfo={detectedMidiInfo}
              speedDialTouched={speedDialTouched}
              speedDialButton={speedDialButton}
              onTogglePlay={handleTogglePlay}
              onSelectSample={handleSelectSample}
              onSelectAttrIndex={handleSelectAttrIndex}
              onSelectPage={handleSelectPage}
              onSetTrackLength={handleSetTrackLength}
              onSetAllTracksLength={handleSetAllTracksLength}
              onCopyPageToNext={handleCopyPageToNext}
              onToggleFollowPlayhead={handleToggleFollowPlayhead}
              onToggleShift={handleToggleShift}
              onKnobParamChange={handleKnobParamChange}
              onKnobTouchChange={handleKnobTouch}
              onToggleStep={handleToggleStep}
              onVelocityChange={handleVelocityChange}
              onToggleMute={handleToggleMute}
              onClearTrack={handleClearTrack}
              onLoadSampleFile={handleLoadSampleFile}
              onResetSampleFile={handleResetSampleFile}
              onBpmChange={setBpm}
              onSwingChange={setSwing}
              onXfaderChange={handleSequencerXfader}
              onXfaderTargetChange={setXfaderTarget}
              onSelectPreset={handleSelectPatternPreset}
              onChaseSettingsChange={setChaseSettings}
              onSyncAllLeds={handleSyncAllLeds}
              onTestLedSweep={handleTestLedSweep}
              onSavePattern={handleSavePattern}
              onLoadSavedPattern={handleLoadSavedPattern}
              onDeleteSavedPattern={handleDeleteSavedPattern}
              onImportPatterns={handleImportPatterns}
              onSpeedDialChange={handleSpeedDialSequencerChange}
              onSpeedDialTouch={handleSpeedDialTouch}
              onSpeedDialButton={handleSequencerSpeedDialButton}
              onAuditionSample={handleAuditionSample}
            />
            <SignalMonitor
              logs={logs}
              onClear={handleClearLogs}
              interfaceMode={interfaceMode}
            />
          </>
        )}

        {activeTab === 'controller' && (
          <>
            <NocturnHardware
              controls={controls}
              knobValues={knobValues}
              knobTouches={knobTouches}
              buttonStates={buttonStates}
              speedDialValue={speedDialValue}
              speedDialTouched={speedDialTouched}
              speedDialButton={speedDialButton}
              xfaderValue={xfaderValue}
              xfaderTouched={xfaderTouched}
              onKnobChange={handleKnobChange}
              onKnobTouch={handleKnobTouch}
              onButtonPress={handleButtonPress}
              onSpeedDialChange={handleSpeedDialChange}
              onSpeedDialTouch={handleSpeedDialTouch}
              onSpeedDialButton={handleSpeedDialButton}
              onXfaderChange={handleXfaderChange}
              onXfaderTouch={handleXfaderTouch}
              onResetAll={handleResetAll}
              onSimulateFeedback={handleSimulateFeedback}
              interfaceMode={interfaceMode}
            />
            <SignalMonitor
              logs={logs}
              onClear={handleClearLogs}
              interfaceMode={interfaceMode}
            />
          </>
        )}

        {activeTab === 'config' && (
          <ConfigEditorTab
            presetKey={presetKey}
            configJson={configJson}
            configError={configError}
            config={config}
            controls={controls}
            onSelectPreset={handleSelectPreset}
            onConfigJsonChange={handleConfigJsonChange}
            onResetPreset={() => handleSelectPreset(presetKey)}
          />
        )}

        {activeTab === 'daemon' && (
          <LaunchDaemonTab settings={plistSettings} onChange={setPlistSettings} />
        )}

        {activeTab === 'help' && (
          <HelpTab tracks={tracks} midiOutChannel={chaseSettings.midiOutChannel} />
        )}
      </main>

      {/* Quiet Version Footer */}
      <footer className="border-t border-zinc-900 px-4 md:px-6 py-3">
        <div className="max-w-7xl mx-auto flex flex-wrap items-center justify-between gap-2 text-xs text-zinc-500">
          <span>NOCTURN.sequencer · v{APP_VERSION}</span>
          <div className="flex flex-wrap items-center gap-4">
            <span>Spacebar to play/stop · Hold CC 81 for SHIFT · MIDI Out Ch {chaseSettings.midiOutChannel}</span>
            <button
              type="button"
              title={`Download native VST3/AU plugin source code as NOCTURNsequencer_v${APP_VERSION}.zip`}
              onClick={() => {
                const { count, filename } = downloadNativePluginZip(APP_VERSION);
                setMidiNotice(`Downloaded NOCTURN.sequencer v${APP_VERSION} VST3/AU JUCE plugin project (${count} files) as ${filename}.`);
              }}
              className="inline-flex items-center gap-1.5 text-xs font-medium px-2.5 py-1 rounded-md bg-zinc-900 hover:bg-zinc-800 border border-zinc-800 text-amber-300 transition-colors whitespace-nowrap"
            >
              <Download className="w-3.5 h-3.5" />
              VST3 / AU Source (.zip)
            </button>
          </div>
        </div>
      </footer>

      <AboutModal open={aboutOpen} version={APP_VERSION} onClose={() => setAboutOpen(false)} />
    </div>
  );
};

export default App;
