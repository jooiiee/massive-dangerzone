import React, { useState, useEffect, useRef, useCallback } from 'react';
import { Language, DecodedSignal } from './types/morse';
import { morseAudio } from './utils/audio';
import { decodeMorseChar, getDitDurationMs } from './utils/morseDecoder';
import { translations } from './locales/translations';
import { TopNav } from './components/TopNav';
import { LOGO_SRC } from './assets/logo';
import { TelegraphKey } from './components/TelegraphKey';
import { MorseAlphabetModal } from './components/MorseAlphabetModal';
import { TrainingDeck } from './components/TrainingDeck';
import { TextToMorsePlayer } from './components/TextToMorsePlayer';
import {
  Volume2,
  VolumeX,
  Copy,
  Check,
  Trash2,
  Radio,
  Sliders,
  Download,
  ArrowRight,
  BookOpen,
} from 'lucide-react';

export default function App() {
  // Locale State
  const [lang, setLang] = useState<Language>('sv');
  const t = translations[lang];

  // Active Tab
  const [activeTab, setActiveTab] = useState<'free' | 'trainer' | 'player'>('free');

  // Keyer & Decoder State
  const [isKeyDown, setIsKeyDown] = useState<boolean>(false);
  const [currentToneDuration, setCurrentToneDuration] = useState<number>(0);
  const [currentBuffer, setCurrentBuffer] = useState<string>('');
  const [decodedText, setDecodedText] = useState<string>('');
  const [lastDecodedChar, setLastDecodedChar] = useState<string>('');
  const [lastDecodedSignal, setLastDecodedSignal] = useState<DecodedSignal | null>(null);
  const [copied, setCopied] = useState<boolean>(false);

  // Settings
  const [wpm, setWpm] = useState<number>(14);
  const [pitch, setPitch] = useState<number>(650);
  const [volume, setVolume] = useState<number>(0.6);
  const [isMuted, setIsMuted] = useState<boolean>(false);
  const [autoSpacing, setAutoSpacing] = useState<boolean>(true);

  // Modal State
  const [isAlphabetModalOpen, setIsAlphabetModalOpen] = useState<boolean>(false);

  // Refs for real-time timing & loops
  const keyDownStartTimeRef = useRef<number | null>(null);
  const keyStateRef = useRef<boolean>(false);
  const currentBufferRef = useRef<string>('');
  const charTimerRef = useRef<number | null>(null);
  const wordTimerRef = useRef<number | null>(null);
  const liveDurationIntervalRef = useRef<number | null>(null);
  const decodedTextContainerRef = useRef<HTMLDivElement | null>(null);

  // Timing math with increased tolerance for multi-letter words
  const ditDurationMs = getDitDurationMs(wpm);
  const dahThresholdMs = Math.round(ditDurationMs * 2);
  // Increased tolerance: gives comfortable breathing room so hesitations don't break characters or words
  const charPauseMs = Math.max(340, Math.round(ditDurationMs * 3.6));
  const wordPauseMs = Math.max(900, Math.round(ditDurationMs * 8.5));

  // Sync Audio Settings
  useEffect(() => {
    morseAudio.setPitch(pitch);
  }, [pitch]);

  useEffect(() => {
    morseAudio.setVolume(volume);
  }, [volume]);

  useEffect(() => {
    morseAudio.setMuted(isMuted);
  }, [isMuted]);

  // Keep ref synced
  useEffect(() => {
    currentBufferRef.current = currentBuffer;
  }, [currentBuffer]);

  // Auto-scroll decoded text
  useEffect(() => {
    if (decodedTextContainerRef.current) {
      decodedTextContainerRef.current.scrollTop =
        decodedTextContainerRef.current.scrollHeight;
    }
  }, [decodedText, currentBuffer]);

  // Commit letter helper
  const commitCurrentLetter = useCallback(() => {
    const code = currentBufferRef.current.trim();
    if (code) {
      const decodedChar = decodeMorseChar(code);
      setDecodedText((prev) => prev + decodedChar);
      setLastDecodedChar(decodedChar);
      setLastDecodedSignal({ char: decodedChar, id: performance.now() + Math.random() });
      setCurrentBuffer('');
      currentBufferRef.current = '';
    }
  }, []);

  // Handle Key Press Down (Physical or On-Screen)
  const handleKeyStart = useCallback(() => {
    if (keyStateRef.current) return;
    keyStateRef.current = true;
    setIsKeyDown(true);

    // Cancel pending pause timers
    if (charTimerRef.current) {
      clearTimeout(charTimerRef.current);
      charTimerRef.current = null;
    }
    if (wordTimerRef.current) {
      clearTimeout(wordTimerRef.current);
      wordTimerRef.current = null;
    }

    const start = performance.now();
    keyDownStartTimeRef.current = start;
    setCurrentToneDuration(0);

    // Start Audio Tone
    morseAudio.startTone();

    // Start live duration counter for UI visual feedback
    if (liveDurationIntervalRef.current) {
      clearInterval(liveDurationIntervalRef.current);
    }
    liveDurationIntervalRef.current = window.setInterval(() => {
      if (keyDownStartTimeRef.current) {
        setCurrentToneDuration(Math.round(performance.now() - keyDownStartTimeRef.current));
      }
    }, 20);
  }, []);

  // Handle Key Release (Physical or On-Screen)
  const handleKeyEnd = useCallback(() => {
    if (!keyStateRef.current) return;
    keyStateRef.current = false;
    setIsKeyDown(false);

    if (liveDurationIntervalRef.current) {
      clearInterval(liveDurationIntervalRef.current);
      liveDurationIntervalRef.current = null;
    }

    // Stop Audio Tone
    morseAudio.stopTone();

    const startTime = keyDownStartTimeRef.current;
    if (startTime === null) return;

    const duration = performance.now() - startTime;
    keyDownStartTimeRef.current = null;
    setCurrentToneDuration(0);

    // Ignore debounce under 20ms
    if (duration < 20) return;

    // Detect Dit or Dah
    const isDah = duration >= dahThresholdMs;
    const element = isDah ? '-' : '.';

    const newBuffer = currentBufferRef.current + element;
    setCurrentBuffer(newBuffer);
    currentBufferRef.current = newBuffer;

    // Set Character Gap Timer (3 dits of silence commits character).
    // Always runs: without it the buffer never decodes into a letter.
    charTimerRef.current = window.setTimeout(() => {
      commitCurrentLetter();

      if (autoSpacing) {
        // Set Word Gap Timer (7 dits of silence appends space)
        wordTimerRef.current = window.setTimeout(() => {
          setDecodedText((prev) => {
            if (prev && !prev.endsWith(' ')) {
              return prev + ' ';
            }
            return prev;
          });
          setLastDecodedChar(' ');
        }, Math.max(50, wordPauseMs - charPauseMs));
      }
    }, charPauseMs);
  }, [dahThresholdMs, autoSpacing, charPauseMs, wordPauseMs, commitCurrentLetter]);

  // Global Keyboard Event Listeners - Always supports both Space and Shift
  useEffect(() => {
    const handleKeyDown = (e: KeyboardEvent) => {
      // Do not capture if typing in an input or textarea
      const target = e.target as HTMLElement;
      if (target.tagName === 'INPUT' || target.tagName === 'TEXTAREA') {
        return;
      }

      const isSpace = e.code === 'Space';
      const isShift = e.key === 'Shift' || e.code === 'ShiftLeft' || e.code === 'ShiftRight';

      if (isSpace || isShift) {
        if (isSpace) {
          e.preventDefault(); // Prevent page scroll on Space
        }
        if (e.repeat) return; // Prevent OS key repeating
        handleKeyStart();
      }
    };

    const handleKeyUp = (e: KeyboardEvent) => {
      const isSpace = e.code === 'Space';
      const isShift = e.key === 'Shift' || e.code === 'ShiftLeft' || e.code === 'ShiftRight';

      if (isSpace || isShift) {
        if (isSpace) {
          e.preventDefault();
        }
        handleKeyEnd();
      }
    };

    // Release the key if the window loses focus mid-tone (e.g. Alt+Tab while
    // holding Shift), otherwise keyup never arrives and the tone keeps sounding
    const handleBlur = () => handleKeyEnd();
    const handleVisibilityChange = () => {
      if (document.hidden) handleKeyEnd();
    };

    window.addEventListener('keydown', handleKeyDown);
    window.addEventListener('keyup', handleKeyUp);
    window.addEventListener('blur', handleBlur);
    document.addEventListener('visibilitychange', handleVisibilityChange);

    return () => {
      window.removeEventListener('keydown', handleKeyDown);
      window.removeEventListener('keyup', handleKeyUp);
      window.removeEventListener('blur', handleBlur);
      document.removeEventListener('visibilitychange', handleVisibilityChange);
    };
  }, [handleKeyStart, handleKeyEnd]);

  // Clipboard handler
  const handleCopy = () => {
    if (!decodedText) return;
    navigator.clipboard.writeText(decodedText);
    setCopied(true);
    setTimeout(() => setCopied(false), 2000);
  };

  // Clear text handler
  const handleClear = () => {
    setDecodedText('');
    setCurrentBuffer('');
    currentBufferRef.current = '';
    setLastDecodedChar('');
    setLastDecodedSignal(null);
  };

  // Download log handler
  const handleDownload = () => {
    if (!decodedText) return;
    const blob = new Blob([decodedText], { type: 'text/plain;charset=utf-8' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = `radioscouter-cw-log-${new Date().toISOString().slice(0, 10)}.txt`;
    link.click();
    URL.revokeObjectURL(url);
  };

  return (
    <div className="min-h-screen flex flex-col bg-slate-50 text-slate-900 font-roboto">
      {/* Top Bar with Three-Zone Contract & Flag Switcher */}
      <TopNav
        lang={lang}
        onToggleLang={(newLang) => setLang(newLang)}
        onOpenAlphabetModal={() => setIsAlphabetModalOpen(true)}
        activeTab={activeTab}
        onChangeTab={(tab) => setActiveTab(tab)}
      />

      {/* Hero Brand Strip */}
      <section className="bg-gradient-to-b from-white via-slate-50 to-purple-50/20 border-b border-slate-200/80 py-6 sm:py-8 px-4 sm:px-6">
        <div className="max-w-7xl mx-auto flex flex-col md:flex-row items-start md:items-center justify-between gap-6">
          <div>
            <div className="flex items-center gap-2 mb-1.5">
              <span className="text-xs font-heading font-extrabold text-rs-purple tracking-widest uppercase">
                {t.orgName}
              </span>
            </div>
            <h1 className="text-2xl sm:text-4xl font-heading font-extrabold text-slate-950 tracking-tight text-balance">
              {t.siteTitle}
            </h1>
            <p className="text-sm sm:text-base text-slate-600 mt-1 max-w-2xl">
              {t.tagline}
            </p>
          </div>

          {/* Quick Action Button for Alphabet Table */}
          <div className="flex items-center gap-3">
            <button
              onClick={() => setIsAlphabetModalOpen(true)}
              className="px-4 py-2.5 bg-white hover:bg-purple-50 border border-slate-200 hover:border-rs-purple text-rs-purple font-semibold text-xs rounded-xl shadow-2xs transition-all flex items-center gap-2"
            >
              <BookOpen className="w-4 h-4 text-rs-purple" />
              <span>{t.alphabetButton}</span>
            </button>
          </div>
        </div>
      </section>

      {/* Main Interactive Stage & Workspace */}
      <main className="flex-1 max-w-7xl mx-auto w-full px-4 sm:px-6 py-6 sm:py-8 space-y-8">
        {/* Mobile Tab Navigation */}
        <div className="md:hidden flex items-center gap-1 bg-slate-200/70 p-1 rounded-xl">
          <button
            onClick={() => setActiveTab('free')}
            className={`flex-1 py-2 text-xs font-semibold rounded-lg transition-all ${
              activeTab === 'free'
                ? 'bg-white text-rs-purple shadow-xs'
                : 'text-slate-600'
            }`}
          >
            {t.tabFreeKeying}
          </button>
          <button
            onClick={() => setActiveTab('trainer')}
            className={`flex-1 py-2 text-xs font-semibold rounded-lg transition-all ${
              activeTab === 'trainer'
                ? 'bg-white text-rs-purple shadow-xs'
                : 'text-slate-600'
            }`}
          >
            {t.tabTrainer}
          </button>
          <button
            onClick={() => setActiveTab('player')}
            className={`flex-1 py-2 text-xs font-semibold rounded-lg transition-all ${
              activeTab === 'player'
                ? 'bg-white text-rs-purple shadow-xs'
                : 'text-slate-600'
            }`}
          >
            {t.tabTextToCw}
          </button>
        </div>

        {/* Tab 1: Free Transmit */}
        {activeTab === 'free' && (
          <div className="grid grid-cols-1 lg:grid-cols-12 gap-8 items-start">
            {/* Left 7 Columns: Keyer Apparatus & Settings */}
            <div className="lg:col-span-7 space-y-6">
              {/* Physical Telegraph Straight Key Card */}
              <div className="bg-white rounded-2xl border border-slate-200/90 shadow-sm p-6 sm:p-8 flex flex-col items-center">
                <TelegraphKey
                  isKeyDown={isKeyDown}
                  currentToneDuration={currentToneDuration}
                  ditDurationMs={ditDurationMs}
                  dahThresholdMs={dahThresholdMs}
                  lang={lang}
                  onKeyStart={handleKeyStart}
                  onKeyEnd={handleKeyEnd}
                />
              </div>

              {/* Real-time Settings Panel */}
              <div className="bg-white rounded-2xl border border-slate-200/90 shadow-sm p-6 space-y-5">
                <div className="flex items-center justify-between pb-3 border-b border-slate-100">
                  <div className="flex items-center gap-2">
                    <Sliders className="w-4 h-4 text-rs-teal" />
                    <h3 className="text-sm font-heading font-bold text-slate-900 uppercase tracking-wider">
                      {t.controlsHeading}
                    </h3>
                  </div>
                  <div className="flex items-center gap-2">
                    <button
                      onClick={() => setIsMuted(!isMuted)}
                      className={`p-1.5 rounded-lg text-xs font-semibold transition-colors flex items-center gap-1.5 ${
                        isMuted
                          ? 'bg-rose-50 text-rose-600'
                          : 'bg-slate-100 text-slate-700 hover:bg-slate-200'
                      }`}
                    >
                      {isMuted ? <VolumeX className="w-4 h-4" /> : <Volume2 className="w-4 h-4" />}
                      <span>{isMuted ? t.mute : t.unmute}</span>
                    </button>
                  </div>
                </div>

                <div className="grid grid-cols-1 sm:grid-cols-2 gap-6">
                  {/* WPM Speed Slider */}
                  <div className="space-y-1.5">
                    <div className="flex items-center justify-between text-xs">
                      <span className="font-semibold text-slate-700">{t.wpmSpeed}</span>
                      <span className="font-mono font-bold text-rs-purple tabular-nums">
                        {wpm} {t.wpmUnit}
                      </span>
                    </div>
                    <input
                      type="range"
                      min={6}
                      max={30}
                      step={1}
                      value={wpm}
                      onChange={(e) => setWpm(Number(e.target.value))}
                      className="w-full accent-rs-purple cursor-pointer"
                    />
                    <div className="flex justify-between text-[10px] text-slate-400 font-mono">
                      <span>6 (Nybörjare)</span>
                      <span>14 (Scout)</span>
                      <span>30 (Pro)</span>
                    </div>
                  </div>

                  {/* Sidetone Pitch Slider */}
                  <div className="space-y-1.5">
                    <div className="flex items-center justify-between text-xs">
                      <span className="font-semibold text-slate-700">{t.pitch}</span>
                      <span className="font-mono font-bold text-rs-teal tabular-nums">
                        {pitch} Hz
                      </span>
                    </div>
                    <input
                      type="range"
                      min={400}
                      max={900}
                      step={25}
                      value={pitch}
                      onChange={(e) => setPitch(Number(e.target.value))}
                      className="w-full accent-rs-teal cursor-pointer"
                    />
                    <div className="flex justify-between text-[10px] text-slate-400 font-mono">
                      <span>400 Hz (Djup)</span>
                      <span>650 Hz (Standard)</span>
                      <span>900 Hz (Hög)</span>
                    </div>
                  </div>
                </div>

                {/* Auto spacing toggle */}
                <div className="pt-2 flex items-center justify-between">
                  <div>
                    <label className="text-xs font-semibold text-slate-800 block cursor-pointer">
                      {t.autoSpacing}
                    </label>
                    <p className="text-[11px] text-slate-500 max-w-md">
                      {t.autoSpacingHint}
                    </p>
                  </div>
                  <input
                    type="checkbox"
                    checked={autoSpacing}
                    onChange={(e) => setAutoSpacing(e.target.checked)}
                    className="w-4 h-4 accent-rs-purple rounded cursor-pointer"
                  />
                </div>
              </div>
            </div>

            {/* Right 5 Columns: Decoded Text Screen & Client-side Receiver */}
            <div className="lg:col-span-5 space-y-6">
              {/* Decoded Morse Monitor Screen */}
              <div className="bg-slate-900 rounded-2xl border border-slate-800 shadow-xl overflow-hidden flex flex-col min-h-[460px]">
                {/* CRT / Header Bar */}
                <div className="px-5 py-3.5 bg-slate-950 border-b border-slate-800 flex items-center justify-between">
                  <div className="flex items-center gap-2">
                    <Radio className="w-4 h-4 text-emerald-400 animate-pulse" />
                    <span className="font-heading text-xs font-bold text-slate-200 tracking-wider uppercase">
                      {t.decodedTextHeading}
                    </span>
                  </div>
                  <div className="flex items-center gap-2 text-xs font-mono">
                    <span className="px-2 py-0.5 rounded bg-emerald-950/80 text-emerald-400 border border-emerald-800/40 text-[10px]">
                      RX ON
                    </span>
                  </div>
                </div>

                {/* Live Buffer Bar */}
                <div className="px-5 py-2.5 bg-slate-900/90 border-b border-slate-800/80 flex items-center justify-between text-xs font-mono">
                  <span className="text-slate-400 text-[11px]">{t.currentBufferLabel}:</span>
                  <div className="flex items-center gap-2">
                    <span className="px-2 py-0.5 bg-slate-800 rounded text-amber-300 font-bold tracking-widest text-sm min-w-[50px] text-center">
                      {currentBuffer || '—'}
                    </span>
                    <span className="text-slate-400">→</span>
                    <span className="px-2 py-0.5 bg-purple-950 text-purple-300 font-bold rounded min-w-[28px] text-center border border-purple-800/50">
                      {currentBuffer ? decodeMorseChar(currentBuffer) : '—'}
                    </span>
                  </div>
                </div>

                {/* Main Decoded Text Field */}
                <div
                  ref={decodedTextContainerRef}
                  className="flex-1 p-5 font-mono text-base sm:text-lg text-emerald-400 leading-relaxed overflow-y-auto whitespace-pre-wrap break-words tracking-wider selection:bg-emerald-500 selection:text-black min-h-[260px]"
                >
                  {decodedText ? (
                    <>
                      <span>{decodedText}</span>
                      <span className="inline-block w-2.5 h-5 bg-emerald-400 animate-pulse ml-1 translate-y-0.5" />
                    </>
                  ) : (
                    <span className="text-slate-600 text-sm font-sans italic">
                      {t.noTextYet}
                    </span>
                  )}
                </div>

                {/* Bottom Bar: Word Count & Action Buttons */}
                <div className="px-5 py-3 bg-slate-950 border-t border-slate-800/90 flex items-center justify-between">
                  <div className="text-xs text-slate-400 font-mono">
                    {decodedText.trim().length} tecken ·{' '}
                    {decodedText.trim() ? decodedText.trim().split(/\s+/).length : 0} ord
                  </div>

                  <div className="flex items-center gap-2">
                    <button
                      onClick={handleCopy}
                      disabled={!decodedText}
                      className="px-3 py-1.5 rounded-lg text-xs font-medium bg-slate-800 text-slate-200 hover:bg-slate-700 disabled:opacity-40 disabled:pointer-events-none transition-colors flex items-center gap-1.5"
                    >
                      {copied ? <Check className="w-3.5 h-3.5 text-emerald-400" /> : <Copy className="w-3.5 h-3.5" />}
                      <span>{copied ? t.copiedText : t.copyText}</span>
                    </button>

                    <button
                      onClick={handleDownload}
                      disabled={!decodedText}
                      className="p-1.5 rounded-lg text-slate-400 hover:text-slate-200 hover:bg-slate-800 disabled:opacity-40 disabled:pointer-events-none transition-colors"
                      title="Ladda ner loggfil"
                    >
                      <Download className="w-3.5 h-3.5" />
                    </button>

                    <button
                      onClick={handleClear}
                      disabled={!decodedText}
                      className="p-1.5 rounded-lg text-slate-400 hover:text-rose-400 hover:bg-slate-800 disabled:opacity-40 disabled:pointer-events-none transition-colors"
                      title={t.clearText}
                    >
                      <Trash2 className="w-3.5 h-3.5" />
                    </button>
                  </div>
                </div>
              </div>

              {/* Quick CW Alphabet Mini Cheat-Sheet Banner */}
              <div className="bg-gradient-to-r from-purple-50 to-white rounded-2xl border border-purple-200/80 p-5 shadow-2xs">
                <div className="flex items-center justify-between mb-3">
                  <h4 className="text-xs font-heading font-extrabold text-rs-purple uppercase tracking-wider">
                    {lang === 'sv' ? 'Snabbguide: Svenska & Scout-CW' : 'Quick Guide: Swedish & Scout CW'}
                  </h4>
                  <button
                    onClick={() => setIsAlphabetModalOpen(true)}
                    className="text-xs font-semibold text-rs-purple hover:underline flex items-center gap-1"
                  >
                    <span>{t.alphabetButton}</span>
                    <ArrowRight className="w-3 h-3" />
                  </button>
                </div>
                <div className="grid grid-cols-4 gap-2 text-center text-xs font-mono">
                  <div className="p-2 bg-white rounded-lg border border-purple-100">
                    <div className="font-bold text-slate-900 text-sm">Å</div>
                    <div className="text-rs-purple font-bold">.--.-</div>
                  </div>
                  <div className="p-2 bg-white rounded-lg border border-purple-100">
                    <div className="font-bold text-slate-900 text-sm">Ä</div>
                    <div className="text-rs-purple font-bold">.-.-</div>
                  </div>
                  <div className="p-2 bg-white rounded-lg border border-purple-100">
                    <div className="font-bold text-slate-900 text-sm">Ö</div>
                    <div className="text-rs-purple font-bold">---.</div>
                  </div>
                  <div className="p-2 bg-white rounded-lg border border-purple-100">
                    <div className="font-bold text-slate-900 text-sm">SOS</div>
                    <div className="text-rs-purple font-bold">...---...</div>
                  </div>
                </div>
              </div>
            </div>
          </div>
        )}

        {/* Tab 2: Training / Challenge Deck */}
        {activeTab === 'trainer' && (
          <div className="grid grid-cols-1 lg:grid-cols-12 gap-8 items-start">
            <div className="lg:col-span-7">
              <TrainingDeck
                lastDecodedSignal={lastDecodedSignal}
                lastDecodedChar={lastDecodedChar}
                currentBuffer={currentBuffer}
                wpm={wpm}
                lang={lang}
              />
            </div>
            <div className="lg:col-span-5 space-y-6">
              {/* Straight key companion in trainer */}
              <div className="bg-white rounded-2xl border border-slate-200/90 shadow-sm p-6 flex flex-col items-center">
                <TelegraphKey
                  isKeyDown={isKeyDown}
                  currentToneDuration={currentToneDuration}
                  ditDurationMs={ditDurationMs}
                  dahThresholdMs={dahThresholdMs}
                  lang={lang}
                  onKeyStart={handleKeyStart}
                  onKeyEnd={handleKeyEnd}
                />
              </div>

              {/* Live buffer display */}
              <div className="p-4 bg-slate-900 rounded-xl text-white font-mono text-xs flex items-center justify-between">
                <span className="text-slate-400">{t.currentBufferLabel}:</span>
                <span className="text-amber-400 font-bold text-sm tracking-widest">
                  {currentBuffer || '—'}
                </span>
                <span className="text-emerald-400 font-bold text-sm">
                  {lastDecodedChar ? `[${lastDecodedChar}]` : ''}
                </span>
              </div>
            </div>
          </div>
        )}

        {/* Tab 3: Text to CW Morse Audio Player */}
        {activeTab === 'player' && (
          <div className="max-w-3xl mx-auto">
            <TextToMorsePlayer wpm={wpm} lang={lang} />
          </div>
        )}
      </main>

      {/* CW Alphabet Reference Modal Table */}
      <MorseAlphabetModal
        isOpen={isAlphabetModalOpen}
        onClose={() => setIsAlphabetModalOpen(false)}
        lang={lang}
        wpm={wpm}
      />

      {/* Footer strictly adhering to the Graphic Profile RSS v1.1 */}
      <footer className="mt-16 bg-white border-t border-slate-200/80 py-10 px-4 sm:px-6">
        <div className="max-w-7xl mx-auto flex flex-col md:flex-row items-center justify-between gap-6">
          <div className="flex flex-col sm:flex-row items-center gap-4 text-center sm:text-left">
            <a
              href="https://radioscouter.se/"
              target="_blank"
              rel="noopener noreferrer"
              className="inline-flex items-center group transition-transform active:scale-98 hover:opacity-90"
              title="RadioScouter i Stockholm - SCØUT"
            >
              <img
                src={LOGO_SRC}
                alt="RadioScouter i Stockholm - SCØUT"
                className="h-9 sm:h-10 w-auto object-contain"
              />
            </a>
            <div className="text-xs text-slate-500 space-y-0.5">
              <p className="font-semibold text-slate-800">© {t.footerAffiliation} 2026</p>
            </div>
          </div>

          {/* Complementary color badges indicator from graphic profile */}
          <div className="flex items-center gap-3">
            <div className="flex items-center gap-1.5" title="RadioScouter Profilfärger">
              <span className="w-3.5 h-3.5 rounded-full bg-[#621388] shadow-2xs" title="Lila #621388" />
              <span className="w-3.5 h-3.5 rounded-full bg-[#882813] shadow-2xs" title="Brunröd #882813" />
              <span className="w-3.5 h-3.5 rounded-full bg-[#398813] shadow-2xs" title="Grön #398813" />
              <span className="w-3.5 h-3.5 rounded-full bg-[#137388] shadow-2xs" title="Blågrön #137388" />
            </div>
            <span className="text-xs text-slate-400 font-mono">SCØUT</span>
          </div>

          <div className="text-xs text-slate-500 text-center md:text-right">
            <p>
              <a
                href="https://radioscouter.se"
                target="_blank"
                rel="noreferrer"
                className="hover:text-rs-purple font-medium"
              >
                RadioScouter.se
              </a>{' '}
              ·{' '}
              <a href="mailto:info@radioscouter.se" className="hover:text-rs-purple">
                info@radioscouter.se
              </a>
            </p>
          </div>
        </div>
      </footer>
    </div>
  );
}
