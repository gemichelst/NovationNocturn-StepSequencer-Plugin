import type { SampleTrack } from '../types/sequencer';
import {
  midiToPan,
  midiToPitchRatio,
  midiToResonanceQ,
  midiToStartOffset,
} from '../data/sequencerPresets';

const midiToSeconds = (val: number, minMs: number, maxMs: number) =>
  (minMs + Math.pow(Math.max(0, Math.min(127, val)) / 127, 2) * (maxMs - minMs)) / 1000;

const midiToCutoff = (val: number) =>
  80 * Math.pow(18000 / 80, Math.max(0, Math.min(127, val)) / 127);

/** Builds a WaveShaper curve: 0..63 = analog soft-clip tanh saturation; 64..127 = adds quantized lo-fi crush. */
function buildDriveCurve(driveMidi: number): Float32Array<ArrayBuffer> {
  const n = 512;
  const curve = new Float32Array(new ArrayBuffer(n * 4));
  const d = Math.max(0, Math.min(127, driveMidi));
  const satAmt = d < 64 ? d / 63 : 1;
  const crushAmt = d >= 64 ? (d - 63) / 64 : 0;
  const gain = 1 + satAmt * 6.5;
  const levels = crushAmt > 0 ? Math.max(4, Math.round(64 - crushAmt * 56)) : 0;

  for (let i = 0; i < n; i++) {
    const x = (i * 2) / (n - 1) - 1;
    let y = Math.tanh(x * gain) / Math.tanh(gain);
    if (levels > 0) {
      y = Math.round(y * levels) / levels;
    }
    curve[i] = y;
  }
  return curve;
}

export interface DrumRenderGraph {
  ctx: BaseAudioContext;
  masterGain: GainNode;
  compressor: DynamicsCompressorNode;
  reverbBus: GainNode;
  delayBus: GainNode;
  delayNode: DelayNode;
  noiseBuffer: AudioBuffer;
  merger: ChannelMergerNode | null;
  availableOutputs: number;
}

export class NocturnDrumEngine {
  private ctx: AudioContext | null = null;
  private graph: DrumRenderGraph | null = null;
  private customBuffers: (AudioBuffer | null)[] = Array(8).fill(null);
  private driveCurveCache = new Map<number, Float32Array<ArrayBuffer>>();

  private getDriveCurve(driveMidi: number): Float32Array<ArrayBuffer> {
    const key = Math.round(driveMidi / 2) * 2;
    let cached = this.driveCurveCache.get(key);
    if (!cached) {
      cached = buildDriveCurve(key);
      if (this.driveCurveCache.size > 64) this.driveCurveCache.clear();
      this.driveCurveCache.set(key, cached);
    }
    return cached;
  }

  private createNoiseBuffer(ctx: BaseAudioContext, seconds: number): AudioBuffer {
    const length = Math.floor(ctx.sampleRate * seconds);
    const buffer = ctx.createBuffer(1, length, ctx.sampleRate);
    const data = buffer.getChannelData(0);
    // Deterministic seeded PRNG for consistent offline WAV stems
    let seed = 0x1235000a;
    for (let i = 0; i < length; i++) {
      seed ^= seed << 13;
      seed ^= seed >>> 17;
      seed ^= seed << 5;
      data[i] = (seed | 0) / 2147483648;
    }
    return buffer;
  }

  private createImpulseResponse(
    ctx: BaseAudioContext,
    duration: number,
    decay: number
  ): AudioBuffer {
    const length = Math.floor(ctx.sampleRate * duration);
    const impulse = ctx.createBuffer(2, length, ctx.sampleRate);
    let seed = 0x70615041;
    for (let ch = 0; ch < 2; ch++) {
      const data = impulse.getChannelData(ch);
      for (let i = 0; i < length; i++) {
        seed ^= seed << 13;
        seed ^= seed >>> 17;
        seed ^= seed << 5;
        const r = (seed | 0) / 2147483648;
        data[i] = r * Math.pow(1 - i / length, decay);
      }
    }
    return impulse;
  }

  public createRenderGraph(
    ctx: BaseAudioContext,
    bpm = 124,
    masterVol = 0.85,
    fxReturn = 0.72
  ): DrumRenderGraph {
    const masterGain = ctx.createGain();
    masterGain.gain.value = masterVol;

    const compressor = ctx.createDynamicsCompressor();
    compressor.threshold.value = -10;
    compressor.knee.value = 18;
    compressor.ratio.value = 4;
    compressor.attack.value = 0.004;
    compressor.release.value = 0.14;

    const reverbBus = ctx.createGain();
    reverbBus.gain.value = Math.max(0, Math.min(1.2, fxReturn * 1.1));
    const reverbNode = ctx.createConvolver();
    reverbNode.buffer = this.createImpulseResponse(ctx, 1.7, 2.4);
    reverbBus.connect(reverbNode);
    reverbNode.connect(compressor);

    const delayBus = ctx.createGain();
    delayBus.gain.value = Math.max(0, Math.min(1.2, fxReturn * 1.1));
    const delayNode = ctx.createDelay(2.0);
    delayNode.delayTime.value = Math.min(1.8, (60 / Math.max(40, bpm)) * 0.75);
    const delayFeedback = ctx.createGain();
    delayFeedback.gain.value = 0.38;
    const delayFilter = ctx.createBiquadFilter();
    delayFilter.type = 'lowpass';
    delayFilter.frequency.value = 3200;

    delayBus.connect(delayNode);
    delayNode.connect(delayFilter);
    delayFilter.connect(delayFeedback);
    delayFeedback.connect(delayNode);
    delayFilter.connect(compressor);

    compressor.connect(masterGain);

    // Optional multi-channel Web Audio output when interface exposes >2 discrete outputs
    let merger: ChannelMergerNode | null = null;
    const maxCh = ctx.destination.maxChannelCount || 2;
    if (maxCh >= 4 && !(ctx instanceof OfflineAudioContext)) {
      try {
        ctx.destination.channelCount = Math.min(18, maxCh);
        ctx.destination.channelCountMode = 'explicit';
        ctx.destination.channelInterpretation = 'discrete';
        merger = ctx.createChannelMerger(ctx.destination.channelCount);
        masterGain.connect(merger, 0, 0);
        merger.connect(ctx.destination);
      } catch {
        merger = null;
        masterGain.connect(ctx.destination);
      }
    } else {
      masterGain.connect(ctx.destination);
    }

    return {
      ctx,
      masterGain,
      compressor,
      reverbBus,
      delayBus,
      delayNode,
      noiseBuffer: this.createNoiseBuffer(ctx, 1.5),
      merger,
      availableOutputs: maxCh,
    };
  }

  private ensureContext(): DrumRenderGraph {
    if (!this.ctx || !this.graph) {
      const AudioCtx =
        window.AudioContext ||
        (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
      this.ctx = new AudioCtx();
      this.graph = this.createRenderGraph(this.ctx, 124, 0.85, 0.72);
    }
    if (this.ctx.state === 'suspended') {
      void this.ctx.resume();
    }
    return this.graph;
  }

  public getAvailableOutputChannels(): number {
    return this.ensureContext().availableOutputs;
  }

  public unlock(): AudioContext {
    this.ensureContext();
    return this.ctx!;
  }

  public getCurrentTime(): number {
    return this.ensureContext().ctx.currentTime;
  }

  public setMasterVolume(norm: number): void {
    if (this.graph && this.ctx) {
      this.graph.masterGain.gain.setTargetAtTime(
        Math.max(0, Math.min(1.2, norm)),
        this.ctx.currentTime,
        0.015
      );
    }
  }

  public setFxReturn(norm: number): void {
    if (this.graph && this.ctx) {
      const val = Math.max(0, Math.min(1.2, norm * 1.1));
      this.graph.reverbBus.gain.setTargetAtTime(val, this.ctx.currentTime, 0.02);
      this.graph.delayBus.gain.setTargetAtTime(val, this.ctx.currentTime, 0.02);
    }
  }

  public setBpm(bpm: number): void {
    if (this.graph && this.ctx) {
      const dottedEighth = (60 / Math.max(40, bpm)) * 0.75;
      this.graph.delayNode.delayTime.setTargetAtTime(
        Math.min(1.8, dottedEighth),
        this.ctx.currentTime,
        0.04
      );
    }
  }

  public async loadCustomSample(trackIndex: number, file: File): Promise<string> {
    const { ctx } = this.ensureContext();
    const arrayBuffer = await file.arrayBuffer();
    const audioBuffer = await ctx.decodeAudioData(arrayBuffer);
    this.customBuffers[trackIndex] = audioBuffer;
    return file.name;
  }

  public clearCustomSample(trackIndex: number): void {
    this.customBuffers[trackIndex] = null;
  }

  public trigger(track: SampleTrack, timeOffsetSec = 0, stepVelocity = 100): void {
    const g = this.ensureContext();
    this.triggerOnGraph(g, track, g.ctx.currentTime + Math.max(0, timeOffsetSec), stepVelocity);
  }

  public triggerAt(track: SampleTrack, whenSec: number, stepVelocity = 100): void {
    const g = this.ensureContext();
    this.triggerOnGraph(g, track, Math.max(g.ctx.currentTime, whenSec), stepVelocity);
  }

  public triggerOnGraph(
    g: DrumRenderGraph,
    track: SampleTrack,
    whenSec: number,
    stepVelocity = 100
  ): void {
    const { ctx, compressor, reverbBus, delayBus, noiseBuffer, merger } = g;
    const now = Math.max(0, whenSec);
    const {
      volume,
      pitch = 64,
      attack,
      decay,
      sustain,
      release,
      filter,
      reverb,
      delay,
      pan = 64,
      resonance = 24,
      drive = 0,
      startOffset = 0,
    } = track.params;

    const pitchRatio = midiToPitchRatio(pitch);
    const clampHz = (hz: number) => Math.min(ctx.sampleRate * 0.45, Math.max(20, hz));

    const velNorm = Math.max(0.08, Math.min(1, stepVelocity / 127));
    const volGain = Math.min(1.1, (volume / 127) * 0.9 * velNorm);
    if (volGain <= 0.001) return;

    const atkSec = midiToSeconds(attack, 1, 500);
    const decSec = midiToSeconds(decay, 15, 1500);
    const susLvl = Math.max(0.0001, (sustain / 127) * 0.85);
    const relSec = midiToSeconds(release, 15, 2000);
    const totalSec = atkSec + decSec + relSec + 0.05;
    const startFrac = midiToStartOffset(startOffset);

    // Voice chain: source -> [optional Drive/Crush WaveShaper] -> LP Filter (w/ RES) -> ADSR Gain -> Stereo Panner -> Route
    const lpFilter = ctx.createBiquadFilter();
    lpFilter.type = 'lowpass';
    lpFilter.frequency.setValueAtTime(midiToCutoff(filter), now);
    lpFilter.Q.setValueAtTime(midiToResonanceQ(resonance), now);

    let inputNode: AudioNode = lpFilter;
    if (drive > 0.5) {
      const shaper = ctx.createWaveShaper();
      shaper.curve = this.getDriveCurve(drive);
      shaper.oversample = drive >= 64 ? 'none' : '2x';
      shaper.connect(lpFilter);
      inputNode = shaper;
    }

    const envGain = ctx.createGain();
    envGain.gain.setValueAtTime(0.0001, now);
    envGain.gain.linearRampToValueAtTime(volGain, now + atkSec);
    envGain.gain.exponentialRampToValueAtTime(
      Math.max(0.0001, volGain * susLvl),
      now + atkSec + decSec
    );
    envGain.gain.exponentialRampToValueAtTime(0.0001, now + atkSec + decSec + relSec);

    const panner = ctx.createStereoPanner();
    panner.pan.setValueAtTime(midiToPan(pan), now);

    lpFilter.connect(envGain);
    envGain.connect(panner);

    // Multi-out routing: main / aux (discrete pair when available) / both
    const route = track.outputRoute ?? 'main';
    const auxPairStart = 2 + track.index * 2;
    const canRouteAux = merger !== null && auxPairStart + 1 < g.availableOutputs;

    if (route === 'main' || route === 'both' || !canRouteAux) {
      panner.connect(compressor);
    }
    if ((route === 'aux' || route === 'both') && canRouteAux && merger) {
      const splitter = ctx.createChannelSplitter(2);
      panner.connect(splitter);
      splitter.connect(merger, 0, auxPairStart);
      splitter.connect(merger, 1, auxPairStart + 1);
    }

    if (reverb > 0) {
      const revSend = ctx.createGain();
      revSend.gain.value = (reverb / 127) * 0.85;
      envGain.connect(revSend);
      revSend.connect(reverbBus);
    }

    if (delay > 0) {
      const dlySend = ctx.createGain();
      dlySend.gain.value = (delay / 127) * 0.75;
      envGain.connect(dlySend);
      dlySend.connect(delayBus);
    }

    // Custom uploaded sample buffer with Sample Start Offset scrub + Pitch
    const custom = this.customBuffers[track.index];
    if (custom) {
      const src = ctx.createBufferSource();
      src.buffer = custom;
      src.playbackRate.setValueAtTime(pitchRatio, now);
      src.connect(inputNode);
      const offsetSec = Math.min(custom.duration * 0.9, custom.duration * startFrac);
      const remainSec = Math.max(0.02, (custom.duration - offsetSec) / Math.max(0.25, pitchRatio));
      src.start(now, offsetSec);
      src.stop(now + Math.max(remainSec + 0.04, totalSec));
      return;
    }

    // Synth voice transient scrub factor (higher STR skips early pitch sweep / transient click)
    const transientMul = 1 - startFrac * 0.65;

    switch (track.voiceKind) {
      case 'kick': {
        const osc = ctx.createOscillator();
        osc.type = 'sine';
        const startF = 42 + (160 - 42) * transientMul;
        osc.frequency.setValueAtTime(clampHz(startF * pitchRatio), now);
        osc.frequency.exponentialRampToValueAtTime(
          clampHz(42 * pitchRatio),
          now + Math.min(0.16, decSec * 0.6 + 0.04) * transientMul
        );
        const subGain = ctx.createGain();
        subGain.gain.setValueAtTime(1.1, now);
        subGain.gain.exponentialRampToValueAtTime(0.001, now + totalSec);
        osc.connect(subGain);
        subGain.connect(inputNode);
        osc.start(now);
        osc.stop(now + totalSec + 0.04);

        if (startFrac < 0.5) {
          const click = ctx.createOscillator();
          click.type = 'triangle';
          click.frequency.setValueAtTime(clampHz(420 * pitchRatio), now);
          click.frequency.exponentialRampToValueAtTime(clampHz(90 * pitchRatio), now + 0.018);
          const clickGain = ctx.createGain();
          clickGain.gain.setValueAtTime(0.35 * (1 - startFrac * 2), now);
          clickGain.gain.exponentialRampToValueAtTime(0.001, now + 0.025);
          click.connect(clickGain);
          clickGain.connect(inputNode);
          click.start(now);
          click.stop(now + 0.03);
        }
        break;
      }
      case 'snare': {
        const noise = ctx.createBufferSource();
        noise.buffer = noiseBuffer;
        const hp = ctx.createBiquadFilter();
        hp.type = 'highpass';
        hp.frequency.setValueAtTime(clampHz(950 * pitchRatio), now);
        const nGain = ctx.createGain();
        nGain.gain.setValueAtTime(0.85, now);
        nGain.gain.exponentialRampToValueAtTime(0.001, now + totalSec);
        noise.connect(hp);
        hp.connect(nGain);
        nGain.connect(inputNode);
        noise.start(now, startFrac * 0.5);
        noise.stop(now + totalSec + 0.03);

        const body = ctx.createOscillator();
        body.type = 'triangle';
        body.frequency.setValueAtTime(clampHz((125 + 85 * transientMul) * pitchRatio), now);
        body.frequency.exponentialRampToValueAtTime(clampHz(125 * pitchRatio), now + 0.09);
        const bGain = ctx.createGain();
        bGain.gain.setValueAtTime(0.55 * transientMul, now);
        bGain.gain.exponentialRampToValueAtTime(0.001, now + Math.min(0.25, totalSec));
        body.connect(bGain);
        bGain.connect(inputNode);
        body.start(now);
        body.stop(now + totalSec + 0.03);
        break;
      }
      case 'closedHat':
      case 'openHat': {
        const noise = ctx.createBufferSource();
        noise.buffer = noiseBuffer;
        const hp = ctx.createBiquadFilter();
        hp.type = 'highpass';
        hp.frequency.setValueAtTime(
          clampHz((track.voiceKind === 'openHat' ? 5600 : 7200) * pitchRatio),
          now
        );
        const bp = ctx.createBiquadFilter();
        bp.type = 'bandpass';
        bp.frequency.setValueAtTime(clampHz(9800 * pitchRatio), now);
        bp.Q.value = 0.8;
        noise.connect(hp);
        hp.connect(bp);
        bp.connect(inputNode);
        noise.start(now, startFrac * 0.6);
        noise.stop(now + totalSec + 0.03);
        break;
      }
      case 'clap': {
        const offsets = startFrac > 0.4 ? [0] : [0, 0.011, 0.022, 0.034];
        for (const off of offsets) {
          const noise = ctx.createBufferSource();
          noise.buffer = noiseBuffer;
          const bp = ctx.createBiquadFilter();
          bp.type = 'bandpass';
          bp.frequency.setValueAtTime(clampHz(1350 * pitchRatio), now + off);
          bp.Q.value = 1.1;
          const burstGain = ctx.createGain();
          burstGain.gain.setValueAtTime(0.0001, now + off);
          burstGain.gain.linearRampToValueAtTime(0.65, now + off + 0.002);
          burstGain.gain.exponentialRampToValueAtTime(
            0.001,
            now + off + (off === offsets[offsets.length - 1] ? totalSec : 0.028)
          );
          noise.connect(bp);
          bp.connect(burstGain);
          burstGain.connect(inputNode);
          noise.start(now + off, startFrac * 0.4);
          noise.stop(now + off + totalSec + 0.05);
        }
        break;
      }
      case 'lowTom': {
        const osc = ctx.createOscillator();
        osc.type = 'sine';
        osc.frequency.setValueAtTime(clampHz((76 + 74 * transientMul) * pitchRatio), now);
        osc.frequency.exponentialRampToValueAtTime(clampHz(76 * pitchRatio), now + 0.22);
        osc.connect(inputNode);
        osc.start(now);
        osc.stop(now + totalSec + 0.04);
        break;
      }
      case 'rim': {
        const osc = ctx.createOscillator();
        osc.type = 'square';
        osc.frequency.setValueAtTime(clampHz(480 * pitchRatio), now);
        const bp = ctx.createBiquadFilter();
        bp.type = 'bandpass';
        bp.frequency.setValueAtTime(clampHz(1600 * pitchRatio), now);
        bp.Q.value = 2.6;
        osc.connect(bp);
        bp.connect(inputNode);
        osc.start(now);
        osc.stop(now + Math.min(0.12, totalSec + 0.02));
        break;
      }
      case 'fmPerc': {
        const carrier = ctx.createOscillator();
        const mod = ctx.createOscillator();
        const modGain = ctx.createGain();
        carrier.type = 'sine';
        mod.type = 'sine';
        carrier.frequency.setValueAtTime(clampHz((220 + 120 * transientMul) * pitchRatio), now);
        carrier.frequency.exponentialRampToValueAtTime(clampHz(220 * pitchRatio), now + 0.14);
        mod.frequency.setValueAtTime(clampHz(610 * pitchRatio), now);
        modGain.gain.setValueAtTime(280 * pitchRatio * transientMul, now);
        modGain.gain.exponentialRampToValueAtTime(10 * pitchRatio, now + 0.16);
        mod.connect(modGain);
        modGain.connect(carrier.frequency);
        carrier.connect(inputNode);
        mod.start(now);
        carrier.start(now);
        mod.stop(now + totalSec + 0.04);
        carrier.stop(now + totalSec + 0.04);
        break;
      }
    }
  }
}

export const drumEngine = new NocturnDrumEngine();
