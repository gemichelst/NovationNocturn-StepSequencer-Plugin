import type { SampleTrack } from '../types/sequencer';
import { midiToPitchRatio } from '../data/sequencerPresets';

const midiToSeconds = (val: number, minMs: number, maxMs: number) =>
  (minMs + Math.pow(Math.max(0, Math.min(127, val)) / 127, 2) * (maxMs - minMs)) / 1000;

const midiToCutoff = (val: number) => 80 * Math.pow(18000 / 80, Math.max(0, Math.min(127, val)) / 127);

export class NocturnDrumEngine {
  private ctx: AudioContext | null = null;
  private masterGain: GainNode | null = null;
  private compressor: DynamicsCompressorNode | null = null;
  private reverbBus: GainNode | null = null;
  private reverbNode: ConvolverNode | null = null;
  private delayBus: GainNode | null = null;
  private delayNode: DelayNode | null = null;
  private delayFeedback: GainNode | null = null;
  private noiseBuffer: AudioBuffer | null = null;
  private customBuffers: (AudioBuffer | null)[] = Array(8).fill(null);

  private ensureContext(): AudioContext {
    if (!this.ctx) {
      const AudioCtx = window.AudioContext || (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
      this.ctx = new AudioCtx();

      this.masterGain = this.ctx.createGain();
      this.masterGain.gain.value = 0.85;

      this.compressor = this.ctx.createDynamicsCompressor();
      this.compressor.threshold.value = -10;
      this.compressor.knee.value = 18;
      this.compressor.ratio.value = 4;
      this.compressor.attack.value = 0.004;
      this.compressor.release.value = 0.14;

      // Stereo impulse response reverb
      this.reverbBus = this.ctx.createGain();
      this.reverbBus.gain.value = 0.7;
      this.reverbNode = this.ctx.createConvolver();
      this.reverbNode.buffer = this.createImpulseResponse(this.ctx, 1.7, 2.4);
      this.reverbBus.connect(this.reverbNode);
      this.reverbNode.connect(this.compressor);

      // Tempo-synced feedback delay
      this.delayBus = this.ctx.createGain();
      this.delayBus.gain.value = 0.75;
      this.delayNode = this.ctx.createDelay(2.0);
      this.delayNode.delayTime.value = 0.36;
      this.delayFeedback = this.ctx.createGain();
      this.delayFeedback.gain.value = 0.38;
      const delayFilter = this.ctx.createBiquadFilter();
      delayFilter.type = 'lowpass';
      delayFilter.frequency.value = 3200;

      this.delayBus.connect(this.delayNode);
      this.delayNode.connect(delayFilter);
      delayFilter.connect(this.delayFeedback);
      this.delayFeedback.connect(this.delayNode);
      delayFilter.connect(this.compressor);

      this.compressor.connect(this.masterGain);
      this.masterGain.connect(this.ctx.destination);

      this.noiseBuffer = this.createNoiseBuffer(this.ctx, 1.5);
    }

    if (this.ctx.state === 'suspended') {
      void this.ctx.resume();
    }
    return this.ctx;
  }

  private createNoiseBuffer(ctx: AudioContext, seconds: number): AudioBuffer {
    const length = Math.floor(ctx.sampleRate * seconds);
    const buffer = ctx.createBuffer(1, length, ctx.sampleRate);
    const data = buffer.getChannelData(0);
    for (let i = 0; i < length; i++) {
      data[i] = Math.random() * 2 - 1;
    }
    return buffer;
  }

  private createImpulseResponse(ctx: AudioContext, duration: number, decay: number): AudioBuffer {
    const length = Math.floor(ctx.sampleRate * duration);
    const impulse = ctx.createBuffer(2, length, ctx.sampleRate);
    for (let ch = 0; ch < 2; ch++) {
      const data = impulse.getChannelData(ch);
      for (let i = 0; i < length; i++) {
        data[i] = (Math.random() * 2 - 1) * Math.pow(1 - i / length, decay);
      }
    }
    return impulse;
  }

  public unlock(): AudioContext {
    return this.ensureContext();
  }

  public getCurrentTime(): number {
    return this.ensureContext().currentTime;
  }

  public setMasterVolume(norm: number): void {
    if (this.masterGain && this.ctx) {
      this.masterGain.gain.setTargetAtTime(Math.max(0, Math.min(1.2, norm)), this.ctx.currentTime, 0.015);
    }
  }

  public setFxReturn(norm: number): void {
    if (this.reverbBus && this.delayBus && this.ctx) {
      const val = Math.max(0, Math.min(1.2, norm * 1.1));
      this.reverbBus.gain.setTargetAtTime(val, this.ctx.currentTime, 0.02);
      this.delayBus.gain.setTargetAtTime(val, this.ctx.currentTime, 0.02);
    }
  }

  public setBpm(bpm: number): void {
    if (this.delayNode && this.ctx) {
      // Dotted 8th note delay
      const dottedEighth = (60 / Math.max(40, bpm)) * 0.75;
      this.delayNode.delayTime.setTargetAtTime(Math.min(1.8, dottedEighth), this.ctx.currentTime, 0.04);
    }
  }

  public async loadCustomSample(trackIndex: number, file: File): Promise<string> {
    const ctx = this.ensureContext();
    const arrayBuffer = await file.arrayBuffer();
    const audioBuffer = await ctx.decodeAudioData(arrayBuffer);
    this.customBuffers[trackIndex] = audioBuffer;
    return file.name;
  }

  public clearCustomSample(trackIndex: number): void {
    this.customBuffers[trackIndex] = null;
  }

  public trigger(track: SampleTrack, timeOffsetSec = 0, stepVelocity = 100): void {
    const ctx = this.ensureContext();
    this.triggerAt(track, ctx.currentTime + Math.max(0, timeOffsetSec), stepVelocity);
  }

  public triggerAt(track: SampleTrack, whenSec: number, stepVelocity = 100): void {
    const ctx = this.ensureContext();
    if (!this.compressor || !this.reverbBus || !this.delayBus || !this.noiseBuffer) return;

    const now = Math.max(ctx.currentTime, whenSec);
    const { volume, pitch = 64, attack, decay, sustain, release, filter, reverb, delay } = track.params;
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

    // Voice output chain: voice -> lowpass filter -> ADSR amp envelope -> dry/reverb/delay
    const lpFilter = ctx.createBiquadFilter();
    lpFilter.type = 'lowpass';
    lpFilter.frequency.setValueAtTime(midiToCutoff(filter), now);
    lpFilter.Q.value = filter < 110 ? 2.0 : 0.7;

    const envGain = ctx.createGain();
    envGain.gain.setValueAtTime(0.0001, now);
    envGain.gain.linearRampToValueAtTime(volGain, now + atkSec);
    envGain.gain.exponentialRampToValueAtTime(
      Math.max(0.0001, volGain * susLvl),
      now + atkSec + decSec
    );
    envGain.gain.exponentialRampToValueAtTime(0.0001, now + atkSec + decSec + relSec);

    lpFilter.connect(envGain);
    envGain.connect(this.compressor);

    if (reverb > 0) {
      const revSend = ctx.createGain();
      revSend.gain.value = (reverb / 127) * 0.85;
      envGain.connect(revSend);
      revSend.connect(this.reverbBus);
    }

    if (delay > 0) {
      const dlySend = ctx.createGain();
      dlySend.gain.value = (delay / 127) * 0.75;
      envGain.connect(dlySend);
      dlySend.connect(this.delayBus);
    }

    // Play uploaded sample buffer if present
    const custom = this.customBuffers[track.index];
    if (custom) {
      const src = ctx.createBufferSource();
      src.buffer = custom;
      src.playbackRate.setValueAtTime(pitchRatio, now);
      src.connect(lpFilter);
      src.start(now);
      src.stop(now + Math.max(custom.duration / Math.max(0.25, pitchRatio) + 0.05, totalSec));
      return;
    }

    // Otherwise synthesize built-in TR drum voice
    switch (track.voiceKind) {
      case 'kick': {
        const osc = ctx.createOscillator();
        osc.type = 'sine';
        osc.frequency.setValueAtTime(clampHz(160 * pitchRatio), now);
        osc.frequency.exponentialRampToValueAtTime(clampHz(42 * pitchRatio), now + Math.min(0.16, decSec * 0.6 + 0.04));
        const subGain = ctx.createGain();
        subGain.gain.setValueAtTime(1.1, now);
        subGain.gain.exponentialRampToValueAtTime(0.001, now + totalSec);
        osc.connect(subGain);
        subGain.connect(lpFilter);
        osc.start(now);
        osc.stop(now + totalSec + 0.04);

        // Subtle beater click
        const click = ctx.createOscillator();
        click.type = 'triangle';
        click.frequency.setValueAtTime(clampHz(420 * pitchRatio), now);
        click.frequency.exponentialRampToValueAtTime(clampHz(90 * pitchRatio), now + 0.018);
        const clickGain = ctx.createGain();
        clickGain.gain.setValueAtTime(0.35, now);
        clickGain.gain.exponentialRampToValueAtTime(0.001, now + 0.025);
        click.connect(clickGain);
        clickGain.connect(lpFilter);
        click.start(now);
        click.stop(now + 0.03);
        break;
      }
      case 'snare': {
        const noise = ctx.createBufferSource();
        noise.buffer = this.noiseBuffer;
        const hp = ctx.createBiquadFilter();
        hp.type = 'highpass';
        hp.frequency.setValueAtTime(clampHz(950 * pitchRatio), now);
        const nGain = ctx.createGain();
        nGain.gain.setValueAtTime(0.85, now);
        nGain.gain.exponentialRampToValueAtTime(0.001, now + totalSec);
        noise.connect(hp);
        hp.connect(nGain);
        nGain.connect(lpFilter);
        noise.start(now);
        noise.stop(now + totalSec + 0.03);

        const body = ctx.createOscillator();
        body.type = 'triangle';
        body.frequency.setValueAtTime(clampHz(210 * pitchRatio), now);
        body.frequency.exponentialRampToValueAtTime(clampHz(125 * pitchRatio), now + 0.09);
        const bGain = ctx.createGain();
        bGain.gain.setValueAtTime(0.55, now);
        bGain.gain.exponentialRampToValueAtTime(0.001, now + Math.min(0.25, totalSec));
        body.connect(bGain);
        bGain.connect(lpFilter);
        body.start(now);
        body.stop(now + totalSec + 0.03);
        break;
      }
      case 'closedHat':
      case 'openHat': {
        const noise = ctx.createBufferSource();
        noise.buffer = this.noiseBuffer;
        const hp = ctx.createBiquadFilter();
        hp.type = 'highpass';
        hp.frequency.setValueAtTime(clampHz((track.voiceKind === 'openHat' ? 5600 : 7200) * pitchRatio), now);
        const bp = ctx.createBiquadFilter();
        bp.type = 'bandpass';
        bp.frequency.setValueAtTime(clampHz(9800 * pitchRatio), now);
        bp.Q.value = 0.8;
        noise.connect(hp);
        hp.connect(bp);
        bp.connect(lpFilter);
        noise.start(now);
        noise.stop(now + totalSec + 0.03);
        break;
      }
      case 'clap': {
        // Multi-burst classic TR clap
        const offsets = [0, 0.011, 0.022, 0.034];
        for (const off of offsets) {
          const noise = ctx.createBufferSource();
          noise.buffer = this.noiseBuffer;
          const bp = ctx.createBiquadFilter();
          bp.type = 'bandpass';
          bp.frequency.setValueAtTime(clampHz(1350 * pitchRatio), now + off);
          bp.Q.value = 1.1;
          const burstGain = ctx.createGain();
          burstGain.gain.setValueAtTime(0.0001, now + off);
          burstGain.gain.linearRampToValueAtTime(0.65, now + off + 0.002);
          burstGain.gain.exponentialRampToValueAtTime(
            0.001,
            now + off + (off === 0.034 ? totalSec : 0.028)
          );
          noise.connect(bp);
          bp.connect(burstGain);
          burstGain.connect(lpFilter);
          noise.start(now + off);
          noise.stop(now + off + totalSec + 0.05);
        }
        break;
      }
      case 'lowTom': {
        const osc = ctx.createOscillator();
        osc.type = 'sine';
        osc.frequency.setValueAtTime(clampHz(150 * pitchRatio), now);
        osc.frequency.exponentialRampToValueAtTime(clampHz(76 * pitchRatio), now + 0.22);
        osc.connect(lpFilter);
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
        bp.connect(lpFilter);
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
        carrier.frequency.setValueAtTime(clampHz(340 * pitchRatio), now);
        carrier.frequency.exponentialRampToValueAtTime(clampHz(220 * pitchRatio), now + 0.14);
        mod.frequency.setValueAtTime(clampHz(610 * pitchRatio), now);
        modGain.gain.setValueAtTime(280 * pitchRatio, now);
        modGain.gain.exponentialRampToValueAtTime(10 * pitchRatio, now + 0.16);
        mod.connect(modGain);
        modGain.connect(carrier.frequency);
        carrier.connect(lpFilter);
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
