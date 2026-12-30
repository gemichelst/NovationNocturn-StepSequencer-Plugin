import { computeTracksLoopSteps } from '../data/sequencerPresets';
import type { SampleTrack } from '../types/sequencer';

function writeVarLen(value: number): number[] {
  let v = Math.max(0, Math.round(value));
  const bytes = [v & 0x7f];
  v >>= 7;
  while (v > 0) {
    bytes.unshift((v & 0x7f) | 0x80);
    v >>= 7;
  }
  return bytes;
}

function writeU32(v: number): number[] {
  return [(v >>> 24) & 0xff, (v >>> 16) & 0xff, (v >>> 8) & 0xff, v & 0xff];
}

function writeU16(v: number): number[] {
  return [(v >>> 8) & 0xff, v & 0xff];
}

interface MidiEvent {
  tick: number;
  bytes: number[];
}

/**
 * Generates a single-track SMF Format 0 (.mid) clip consolidating all 8 lanes
 * onto one piano-roll track with baked-in polymetric LCM loop length, swing,
 * velocities, per-lane MIDI notes, and optional per-lane MIDI channels.
 */
export function buildMidiClipBytes(
  tracks: SampleTrack[],
  bpm: number,
  swingPct: number,
  options: {
    globalChannel?: number;
    perLaneChannels?: boolean;
  } = {}
): Uint8Array {
  const ppq = 480;
  const ticksPer16th = ppq / 4; // 120 ticks
  const loopSteps = computeTracksLoopSteps(tracks);
  const swingDelayTicks = Math.round((Math.max(0, Math.min(65, swingPct)) / 100) * ticksPer16th * 0.66);
  const globalCh = Math.max(0, Math.min(15, (options.globalChannel ?? 10) - 1));
  const perLane = Boolean(options.perLaneChannels);

  const events: MidiEvent[] = [];

  // Track name meta event
  const title = 'NOCTURN.sequencer';
  events.push({
    tick: 0,
    bytes: [0xff, 0x03, title.length, ...Array.from(title).map((c) => c.charCodeAt(0))],
  });

  // Tempo meta event (microseconds per quarter note)
  const usPerQuarter = Math.round(60_000_000 / Math.max(40, Math.min(240, bpm)));
  events.push({
    tick: 0,
    bytes: [0xff, 0x51, 0x03, (usPerQuarter >>> 16) & 0xff, (usPerQuarter >>> 8) & 0xff, usPerQuarter & 0xff],
  });

  // Time signature 4/4
  events.push({
    tick: 0,
    bytes: [0xff, 0x58, 0x04, 4, 2, 24, 8],
  });

  for (const track of tracks) {
    if (track.muted) continue;
    const ch = perLane ? track.index & 0x0f : globalCh;
    const note = Math.max(0, Math.min(127, Math.round(track.midiNote ?? 36 + track.index)));

    for (let step = 0; step < loopSteps; step++) {
      const local = step % track.stepLength;
      if (!track.steps[local]) continue;
      const vel = Math.max(12, Math.min(127, Math.round(track.velocities[local] ?? 96)));
      const startTick = step * ticksPer16th + (step % 2 === 1 ? swingDelayTicks : 0);
      const endTick = Math.min(loopSteps * ticksPer16th - 1, startTick + Math.round(ticksPer16th * 0.72));

      events.push({ tick: startTick, bytes: [0x90 | ch, note, vel] });
      events.push({ tick: Math.max(startTick + 10, endTick), bytes: [0x80 | ch, note, 0] });
    }
  }

  // Sort by tick, Note Off before Note On at identical tick
  events.sort((a, b) => {
    if (a.tick !== b.tick) return a.tick - b.tick;
    const aIsOff = (a.bytes[0] & 0xf0) === 0x80 ? 0 : 1;
    const bIsOff = (b.bytes[0] & 0xf0) === 0x80 ? 0 : 1;
    return aIsOff - bIsOff;
  });

  const trackData: number[] = [];
  let lastTick = 0;
  for (const ev of events) {
    const delta = Math.max(0, ev.tick - lastTick);
    lastTick = ev.tick;
    trackData.push(...writeVarLen(delta), ...ev.bytes);
  }

  // End of track at exact loop end so DAW loops cleanly
  const loopEndTick = loopSteps * ticksPer16th;
  trackData.push(...writeVarLen(Math.max(0, loopEndTick - lastTick)), 0xff, 0x2f, 0x00);

  // Header chunk (MThd): format 0 (single consolidated track), 1 track, ppq
  const header = [
    0x4d, 0x54, 0x68, 0x64,
    ...writeU32(6),
    ...writeU16(0),
    ...writeU16(1),
    ...writeU16(ppq),
  ];
  const mtrk = [0x4d, 0x54, 0x72, 0x6b, ...writeU32(trackData.length), ...trackData];

  return new Uint8Array([...header, ...mtrk]);
}

export function createMidiClipBlob(
  tracks: SampleTrack[],
  bpm: number,
  swingPct: number,
  options: { globalChannel?: number; perLaneChannels?: boolean } = {}
): Blob {
  const bytes = buildMidiClipBytes(tracks, bpm, swingPct, options);
  return new Blob([bytes.buffer as ArrayBuffer], { type: 'audio/midi' });
}

export function downloadMidiClip(
  tracks: SampleTrack[],
  bpm: number,
  swingPct: number,
  filename = 'NOCTURN_pattern.mid',
  options: { globalChannel?: number; perLaneChannels?: boolean } = {}
): void {
  const blob = createMidiClipBlob(tracks, bpm, swingPct, options);
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}
