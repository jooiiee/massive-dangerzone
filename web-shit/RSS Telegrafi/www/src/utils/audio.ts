/**
 * Web Audio API CW Sidetone Synthesizer
 * Provides click-free amateur radio telegraphy audio feedback
 */

class MorseAudioSynthesizer {
  private ctx: AudioContext | null = null;
  private oscillator: OscillatorNode | null = null;
  private gainNode: GainNode | null = null;
  private isToneActive = false;
  private pitch = 650; // Hz
  private volume = 0.6; // 0 - 1
  private muted = false;
  private currentPlayAbort: (() => void) | null = null;

  private initContext() {
    if (!this.ctx) {
      const AudioCtxClass = window.AudioContext || (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
      this.ctx = new AudioCtxClass();
    }
    if (this.ctx.state === 'suspended') {
      this.ctx.resume();
    }
  }

  public setPitch(freq: number) {
    this.pitch = Math.max(300, Math.min(1200, freq));
    if (this.oscillator && this.ctx) {
      this.oscillator.frequency.setValueAtTime(this.pitch, this.ctx.currentTime);
    }
  }

  public getPitch(): number {
    return this.pitch;
  }

  public setVolume(vol: number) {
    this.volume = Math.max(0, Math.min(1, vol));
    if (this.isToneActive && this.gainNode && this.ctx && !this.muted) {
      this.gainNode.gain.setValueAtTime(this.volume, this.ctx.currentTime);
    }
  }

  public getVolume(): number {
    return this.volume;
  }

  public setMuted(muted: boolean) {
    this.muted = muted;
    if (muted && this.isToneActive && this.gainNode && this.ctx) {
      this.gainNode.gain.setValueAtTime(0, this.ctx.currentTime);
    } else if (!muted && this.isToneActive && this.gainNode && this.ctx) {
      this.gainNode.gain.setValueAtTime(this.volume, this.ctx.currentTime);
    }
  }

  public isMute(): boolean {
    return this.muted;
  }

  /**
   * Start sounding continuous tone with soft click-suppression attack (5ms ramp)
   */
  public startTone() {
    this.initContext();
    if (!this.ctx) return;
    if (this.isToneActive) return;

    const now = this.ctx.currentTime;
    const osc = this.ctx.createOscillator();
    const gain = this.ctx.createGain();

    osc.type = 'sine';
    osc.frequency.setValueAtTime(this.pitch, now);

    // Envelope: initial 0, quick linear ramp up (5ms)
    gain.gain.setValueAtTime(0.0001, now);
    if (!this.muted) {
      gain.gain.linearRampToValueAtTime(this.volume, now + 0.006);
    } else {
      gain.gain.setValueAtTime(0, now);
    }

    osc.connect(gain);
    gain.connect(this.ctx.destination);
    osc.start(now);

    this.oscillator = osc;
    this.gainNode = gain;
    this.isToneActive = true;
  }

  /**
   * Stop sounding tone with soft decay ramp (7ms) to prevent key-click artifact
   */
  public stopTone() {
    if (!this.ctx || !this.isToneActive || !this.gainNode || !this.oscillator) {
      this.isToneActive = false;
      return;
    }

    const now = this.ctx.currentTime;
    const gain = this.gainNode;
    const osc = this.oscillator;

    // Decay smoothly to zero
    gain.gain.cancelScheduledValues(now);
    gain.gain.setValueAtTime(gain.gain.value, now);
    gain.gain.linearRampToValueAtTime(0.0001, now + 0.008);

    setTimeout(() => {
      try {
        osc.stop();
        osc.disconnect();
        gain.disconnect();
      } catch {
        // already stopped
      }
    }, 15);

    this.oscillator = null;
    this.gainNode = null;
    this.isToneActive = false;
  }

  /**
   * Plays a single pre-timed element (dit or dah)
   */
  public playPulse(durationMs: number): Promise<void> {
    return new Promise((resolve) => {
      this.startTone();
      setTimeout(() => {
        this.stopTone();
        resolve();
      }, durationMs);
    });
  }

  /**
   * Stop any running sequence
   */
  public abortPlayback() {
    if (this.currentPlayAbort) {
      this.currentPlayAbort();
      this.currentPlayAbort = null;
    }
    this.stopTone();
  }

  /**
   * Play a full morse string (e.g. "... --- ...") at a specific WPM
   */
  public async playMorse(
    morseCode: string,
    wpm: number,
    onElement?: (index: number, element: string) => void
  ): Promise<void> {
    this.abortPlayback();

    const ditMs = Math.round(1200 / Math.max(5, Math.min(45, wpm)));
    const dahMs = ditMs * 3;
    const elementPauseMs = ditMs;
    const letterPauseMs = ditMs * 3;
    const wordPauseMs = ditMs * 7;

    let aborted = false;
    this.currentPlayAbort = () => {
      aborted = true;
    };

    const delay = (ms: number) =>
      new Promise<void>((resolve) => {
        const timer = setTimeout(() => resolve(), ms);
        if (aborted) {
          clearTimeout(timer);
          resolve();
        }
      });

    for (let i = 0; i < morseCode.length; i++) {
      if (aborted) break;
      const char = morseCode[i];

      if (onElement) onElement(i, char);

      if (char === '.') {
        await this.playPulse(ditMs);
        await delay(elementPauseMs);
      } else if (char === '-' || char === '—') {
        await this.playPulse(dahMs);
        await delay(elementPauseMs);
      } else if (char === ' ') {
        // Intra-character already added 1 dit, so add 2 more to make 3
        await delay(Math.max(0, letterPauseMs - elementPauseMs));
      } else if (char === '/') {
        // Word space (7 dits total)
        await delay(Math.max(0, wordPauseMs - letterPauseMs));
      }
    }

    this.currentPlayAbort = null;
  }
}

export const morseAudio = new MorseAudioSynthesizer();
