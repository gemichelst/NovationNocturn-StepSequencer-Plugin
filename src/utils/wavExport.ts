import { drumEngine } from '../audio/drumEngine';
import { computeTracksLoopSteps } from '../data/sequencerPresets';
import type { SampleTrack } from '../types/sequencer';

function writeString(view: DataView, offset: number, text: string): void {
  for (let i = 0; i < text.length; i++) {
    view.setUint8(offset + i, text.charCodeAt(i));
  }
}

export function encodeStereoWav16(left: Float32Array, right: Float32Array, sampleRate: number): Blob {
  const numFrames = Math.min(left.length, right.length);
  const dataBytes = numFrames * 2 * 2; // 2 channels * 16-bit
  const buf = new ArrayBuffer(44 + dataBytes);
  const view = new DataView(buf);

  writeString(view, 0, 'RIFF');
  view.setUint32(4, 36 + dataBytes, true);
  writeString(view, 8, 'WAVE');
  writeString(view, 12, 'fmt ');
  view.setUint32(16, 16, true); // PCM chunk size
  view.setUint16(20, 1, true); // PCM format
  view.setUint16(22, 2, true); // Stereo
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, sampleRate * 4, true); // Byte rate
  view.setUint16(32, 4, true); // Block align
  view.setUint16(34, 16, true); // Bits per sample
  writeString(view, 36, 'data');
  view.setUint32(40, dataBytes, true);

  let pos = 44;
  for (let i = 0; i < numFrames; i++) {
    const l = Math.max(-1, Math.min(1, left[i]));
    const r = Math.max(-1, Math.min(1, right[i]));
    view.setInt16(pos, l < 0 ? l * 0x8000 : l * 0x7fff, true); pos += 2;
    view.setInt16(pos, r < 0 ? r * 0x8000 : r * 0x7fff, true); pos += 2;
  }

  return new Blob([buf], { type: 'audio/wav' });
}

/**
 * Renders a Loop-Optimized WAV by executing 2 full passes of the active pattern
 * (so reverb/delay tails wrap seamlessly from pass 1 into the start of pass 2)
 * and extracting exactly 1 loop cycle starting at pass 2.
 */
export async function renderLoopOptimizedWav(
  tracks: SampleTrack[],
  bpm: number,
  swingPct: number,
  options: {
    stemTrackIndex?: number | null; // null = full master mix, 0..7 = single stem
    masterVolume?: number;
    fxReturn?: number;
    sampleRate?: number;
  } = {}
): Promise<{ blob: Blob; filename: string; loopSteps: number }> {
  const sampleRate = options.sampleRate ?? 44100;
  const loopSteps = computeTracksLoopSteps(tracks);
  const stepSec = 60 / Math.max(40, Math.min(240, bpm)) / 4;
  const loopDurationSec = loopSteps * stepSec;
  const swingDelaySec = (Math.max(0, Math.min(65, swingPct)) / 100) * stepSec * 0.66;

  // Render 2 full passes (pass 1 warms up reverb/delay; pass 2 is extracted seamlessly)
  const totalFrames = Math.ceil(loopDurationSec * 2 * sampleRate) + 128;
  const offline = new OfflineAudioContext(2, totalFrames, sampleRate);
  const graph = drumEngine.createRenderGraph(
    offline,
    bpm,
    options.masterVolume ?? 0.85,
    options.fxReturn ?? 0.72
  );

  const onlyStem = options.stemTrackIndex ?? null;
  for (let pass = 0; pass < 2; pass++) {
    const passStart = pass * loopDurationSec;
    for (let step = 0; step < loopSteps; step++) {
      const whenSec = passStart + step * stepSec + (step % 2 === 1 ? swingDelaySec : 0);
      for (const track of tracks) {
        if (onlyStem !== null && track.index !== onlyStem) continue;
        if (onlyStem === null && track.muted) continue;
        const local = step % track.stepLength;
        if (!track.steps[local]) continue;
        const vel = track.velocities[local] ?? 96;
        drumEngine.triggerOnGraph(graph, track, whenSec, vel);
      }
    }
  }

  const rendered = await offline.startRendering();
  const loopFrames = Math.max(1, Math.round(loopDurationSec * sampleRate));
  const pass2Offset = Math.min(rendered.length - loopFrames, loopFrames);
  const srcL = rendered.getChannelData(0);
  const srcR = rendered.getChannelData(1);

  const outL = new Float32Array(loopFrames);
  const outR = new Float32Array(loopFrames);
  for (let i = 0; i < loopFrames; i++) {
    outL[i] = srcL[pass2Offset + i] ?? 0;
    outR[i] = srcR[pass2Offset + i] ?? 0;
  }

  const stemTag = onlyStem !== null ? `_K${onlyStem + 1}` : '_MASTER';
  const filename = `NOCTURN_${Math.round(bpm)}BPM_${loopSteps}st${stemTag}.wav`;
  return {
    blob: encodeStereoWav16(outL, outR, sampleRate),
    filename,
    loopSteps,
  };
}

export async function downloadLoopOptimizedWav(
  tracks: SampleTrack[],
  bpm: number,
  swingPct: number,
  options: { stemTrackIndex?: number | null; masterVolume?: number; fxReturn?: number } = {}
): Promise<{ filename: string; loopSteps: number }> {
  const { blob, filename, loopSteps } = await renderLoopOptimizedWav(tracks, bpm, swingPct, options);
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  setTimeout(() => URL.revokeObjectURL(url), 1000);
  return { filename, loopSteps };
}
