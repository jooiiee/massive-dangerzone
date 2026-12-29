import React, { useState, useEffect, useCallback, useRef } from 'react';
import { TrainerLevel, TrainerChallenge, DecodedSignal } from '../types/morse';
import { morseAudio } from '../utils/audio';
import { encodeStringToMorse, CHAR_TO_MORSE } from '../utils/morseDecoder';
import { translations } from '../locales/translations';
import { CheckCircle2, RotateCcw, Volume2, Trophy, Flame, ChevronRight, ChevronLeft, RefreshCw, XCircle } from 'lucide-react';

interface TrainingDeckProps {
  lastDecodedSignal?: DecodedSignal | null;
  lastDecodedChar: string;
  currentBuffer: string;
  wpm: number;
  lang: 'sv' | 'en';
}

const CHALLENGES: Record<Exclude<TrainerLevel, 'dictionary'>, TrainerChallenge[]> = {
  basics: [
    { target: 'E', code: '.', hintSv: 'Kortaste tecknet (1 dit)', hintEn: 'Shortest sign (1 dit)' },
    { target: 'T', code: '-', hintSv: 'Enkel lång ton (1 dah)', hintEn: 'Single long tone (1 dah)' },
    { target: 'I', code: '..', hintSv: 'Två korta toner', hintEn: 'Two dits' },
    { target: 'M', code: '--', hintSv: 'Två långa toner', hintEn: 'Two dahs' },
    { target: 'A', code: '.-', hintSv: 'Kort-lång (Dit-Dah)', hintEn: 'Dit-Dah' },
    { target: 'N', code: '-.', hintSv: 'Lång-kort (Dah-Dit)', hintEn: 'Dah-Dit' },
  ],
  scout: [
    { target: 'S', code: '...', hintSv: 'Tre korta toner', hintEn: 'Three dits' },
    { target: 'O', code: '---', hintSv: 'Tre långa toner', hintEn: 'Three dahs' },
    { target: 'H', code: '....', hintSv: 'Fyra korta toner', hintEn: 'Four dits' },
    { target: '5', code: '.....', hintSv: 'Fem korta toner', hintEn: 'Five dits' },
    { target: '0', code: '-----', hintSv: 'Fem långa toner', hintEn: 'Five dahs' },
    { target: 'SOS', code: '...---...', hintSv: 'Klassisk internationell nödsignal', hintEn: 'International distress signal' },
  ],
  swedish: [
    { target: 'Å', code: '.--.-', hintSv: 'Svenskt Å (.--.-)', hintEn: 'Swedish Å (.--.-)' },
    { target: 'Ä', code: '.-.-', hintSv: 'Svenskt Ä (.-.-)', hintEn: 'Swedish Ä (.-.-)' },
    { target: 'Ö', code: '---.', hintSv: 'Svenskt Ö (---.)', hintEn: 'Swedish Ö (---.)' },
    { target: 'É', code: '..-..', hintSv: 'Franskt É (..-..)', hintEn: 'French É (..-..)' },
    { target: 'B', code: '-...', hintSv: 'Bertil (-...)', hintEn: 'Bravo (-...)' },
    { target: 'K', code: '-.-', hintSv: 'Kalle / K (-.-)', hintEn: 'Kilo (-.-)' },
  ],
  scout_cw: [
    { target: 'CQ', code: '-.-. --.-', hintSv: 'Allmänt anrop i etern', hintEn: 'General call to all stations' },
    { target: '73', code: '--... ...--', hintSv: 'Bästa hälsningar bland radioamatörer', hintEn: 'Best regards in ham radio' },
    { target: 'DE', code: '-.. .', hintSv: 'Från / Här sänder', hintEn: 'From / This is' },
    { target: 'SK', code: '...-.-', hintSv: 'Avslutning av kontakt (Silent Key)', hintEn: 'End of contact' },
    { target: 'AR', code: '.-.-.', hintSv: 'Slut på meddelande', hintEn: 'End of message' },
  ],
};

const SWEDISH_DICTIONARY = [
  'RADIO', 'SCOUT', 'LÄGER', 'ELD', 'SKOG', 'KARTA', 'KOMPASS',
  'SIGNAL', 'VÄDER', 'HEM', 'BÅT', 'ANTENN', 'VATTEN', 'SOL',
  'NORD', 'KNOP', 'VIND', 'FJÄLL', 'PATRULL', 'TÄLT', 'MORA',
  'VÄN', 'FYR', 'ÅSKA', 'STJÄRNA'
];

const ENGLISH_DICTIONARY = [
  'RADIO', 'SCOUT', 'CAMP', 'FIRE', 'FOREST', 'MAP', 'COMPASS',
  'SIGNAL', 'WEATHER', 'BOAT', 'ANTENNA', 'WATER', 'SUN', 'NORTH',
  'KNOT', 'WIND', 'PATROL', 'TENT', 'TRAIL', 'TOWER', 'STAR',
  'CALL', 'HIKE', 'BEACON', 'BEAR'
];

const generateDictionaryChallenges = (language: 'sv' | 'en'): TrainerChallenge[] => {
  const dict = language === 'sv' ? SWEDISH_DICTIONARY : ENGLISH_DICTIONARY;
  // Pick 5 random words
  const shuffled = [...dict].sort(() => Math.random() - 0.5).slice(0, 5);
  return shuffled.map((word) => ({
    target: word,
    code: encodeStringToMorse(word),
    hintSv: `Svenskt ordboksord (${word.length} bokstäver)`,
    hintEn: `Dictionary word (${word.length} letters)`,
  }));
};

const LEVEL_ORDER: TrainerLevel[] = ['basics', 'scout', 'swedish', 'scout_cw', 'dictionary'];

export const TrainingDeck: React.FC<TrainingDeckProps> = ({
  lastDecodedSignal,
  lastDecodedChar,
  currentBuffer,
  wpm,
  lang,
}) => {
  const t = translations[lang];
  const [level, setLevel] = useState<TrainerLevel>('basics');
  const [currentIndex, setCurrentIndex] = useState(0);
  const [score, setScore] = useState(0);
  const [streak, setStreak] = useState(0);
  const [isSuccess, setIsSuccess] = useState(false);
  const [lastAttemptStatus, setLastAttemptStatus] = useState<'idle' | 'wrong' | 'correct'>('idle');
  const [lastAttemptChar, setLastAttemptChar] = useState('');
  const [accumulatedInput, setAccumulatedInput] = useState('');
  const [dictionaryChallenges, setDictionaryChallenges] = useState<TrainerChallenge[]>(() =>
    generateDictionaryChallenges(lang)
  );

  // Ref to track last processed decoded signal so stale or prior transmissions are never re-evaluated
  const lastProcessedSignalIdRef = useRef<number | null>(lastDecodedSignal?.id ?? null);

  // Regenerate dictionary challenges when language changes
  useEffect(() => {
    setDictionaryChallenges(generateDictionaryChallenges(lang));
  }, [lang]);

  const challenges = level === 'dictionary' ? dictionaryChallenges : CHALLENGES[level];
  const isLastInLevel = currentIndex >= challenges.length - 1;
  const activeChallenge = challenges[currentIndex % challenges.length] || challenges[0];

  // Persistent reference for the 2-second auto advance timer
  const advanceTimerRef = useRef<number | null>(null);
  // Idle reset timer for multi-letter words (10s tolerance)
  const idleResetTimerRef = useRef<number | null>(null);

  // Advance action: moves to next character, or to next level if on last character
  const advanceAction = useCallback(() => {
    // Clear timers
    if (advanceTimerRef.current !== null) {
      window.clearTimeout(advanceTimerRef.current);
      advanceTimerRef.current = null;
    }
    if (idleResetTimerRef.current !== null) {
      window.clearTimeout(idleResetTimerRef.current);
      idleResetTimerRef.current = null;
    }

    // Mark current signal as already consumed so the next target starts completely clean
    lastProcessedSignalIdRef.current = lastDecodedSignal?.id ?? null;

    setIsSuccess(false);
    setLastAttemptStatus('idle');
    setLastAttemptChar('');
    setAccumulatedInput('');

    if (isLastInLevel) {
      if (level === 'dictionary') {
        // Repeat level 5 with freshly generated random dictionary words
        setDictionaryChallenges(generateDictionaryChallenges(lang));
        setCurrentIndex(0);
      } else {
        const currentLevelIdx = LEVEL_ORDER.indexOf(level);
        const nextLevel = LEVEL_ORDER[(currentLevelIdx + 1) % LEVEL_ORDER.length];
        setLevel(nextLevel);
        setCurrentIndex(0);
        if (nextLevel === 'dictionary') {
          setDictionaryChallenges(generateDictionaryChallenges(lang));
        }
      }
    } else {
      setCurrentIndex((prev) => prev + 1);
    }
  }, [isLastInLevel, level, lang, lastDecodedSignal]);

  // Previous action: moves to previous character, or wraps within level
  const prevAction = useCallback(() => {
    // Clear timers
    if (advanceTimerRef.current !== null) {
      window.clearTimeout(advanceTimerRef.current);
      advanceTimerRef.current = null;
    }
    if (idleResetTimerRef.current !== null) {
      window.clearTimeout(idleResetTimerRef.current);
      idleResetTimerRef.current = null;
    }

    // Mark current signal as already consumed so the previous target starts clean
    lastProcessedSignalIdRef.current = lastDecodedSignal?.id ?? null;

    setIsSuccess(false);
    setLastAttemptStatus('idle');
    setLastAttemptChar('');
    setAccumulatedInput('');

    if (currentIndex > 0) {
      setCurrentIndex((prev) => prev - 1);
    } else {
      setCurrentIndex(challenges.length - 1);
    }
  }, [currentIndex, challenges.length, lastDecodedSignal]);

  // Keep refs to the latest actions so timer/keyboard callbacks never have stale closures
  const advanceActionRef = useRef(advanceAction);
  useEffect(() => {
    advanceActionRef.current = advanceAction;
  }, [advanceAction]);

  const prevActionRef = useRef(prevAction);
  useEffect(() => {
    prevActionRef.current = prevAction;
  }, [prevAction]);

  // Keyboard navigation for arrow keys: Left/Up for previous, Right/Down for next
  useEffect(() => {
    const handleKeyDown = (e: KeyboardEvent) => {
      // Do not intercept if typing inside input, textarea, or interacting with a select
      const target = e.target as HTMLElement | null;
      if (target) {
        const tagName = target.tagName;
        if (tagName === 'INPUT' || tagName === 'TEXTAREA' || tagName === 'SELECT') {
          return;
        }
      }

      if (e.key === 'ArrowRight' || e.code === 'ArrowRight' || e.key === 'ArrowDown' || e.code === 'ArrowDown') {
        e.preventDefault();
        advanceActionRef.current();
      } else if (e.key === 'ArrowLeft' || e.code === 'ArrowLeft' || e.key === 'ArrowUp' || e.code === 'ArrowUp') {
        e.preventDefault();
        prevActionRef.current();
      }
    };

    window.addEventListener('keydown', handleKeyDown);
    return () => {
      window.removeEventListener('keydown', handleKeyDown);
    };
  }, []);

  // Clean up timers on unmount
  useEffect(() => {
    return () => {
      if (advanceTimerRef.current !== null) {
        window.clearTimeout(advanceTimerRef.current);
      }
      if (idleResetTimerRef.current !== null) {
        window.clearTimeout(idleResetTimerRef.current);
      }
    };
  }, []);

  // Trigger match success and schedule guaranteed 2-second auto-advance
  const triggerSuccess = useCallback(() => {
    setIsSuccess(true);
    setLastAttemptStatus('correct');
    setScore((s) => s + 10 + streak * 2);
    setStreak((st) => st + 1);

    if (idleResetTimerRef.current !== null) {
      window.clearTimeout(idleResetTimerRef.current);
      idleResetTimerRef.current = null;
    }

    if (advanceTimerRef.current !== null) {
      window.clearTimeout(advanceTimerRef.current);
    }

    advanceTimerRef.current = window.setTimeout(() => {
      advanceActionRef.current();
    }, 2000);
  }, [streak]);

  // Manual reset of current word
  const handleResetWord = useCallback(() => {
    setAccumulatedInput('');
    setLastAttemptChar('');
    setLastAttemptStatus('idle');
    if (idleResetTimerRef.current !== null) {
      window.clearTimeout(idleResetTimerRef.current);
      idleResetTimerRef.current = null;
    }
  }, []);

  // Listen to incoming decoded morse signal ONLY when a new transmission event occurs
  useEffect(() => {
    if (!lastDecodedSignal) return;

    // Ignore if this exact signal was already processed
    if (lastProcessedSignalIdRef.current === lastDecodedSignal.id) return;
    lastProcessedSignalIdRef.current = lastDecodedSignal.id;

    // If currently in 2-second celebratory countdown, ignore subsequent inputs
    if (isSuccess) return;

    const incoming = (lastDecodedSignal.char || '').trim().toUpperCase();
    if (!incoming || incoming === ' ') return;

    const target = activeChallenge.target.toUpperCase();

    // 1. Single character or exact direct word match (e.g. 'E', 'Å', 'SOS', 'SK')
    if (incoming === target) {
      setAccumulatedInput(target);
      setLastAttemptChar(target);
      triggerSuccess();
      return;
    }

    // 2. Multi-letter words (e.g. 'CQ', '73', 'DE', 'RADIO', 'SCOUT')
    if (target.length > 1) {
      const nextExpectedLetter = target[accumulatedInput.length];

      // Refresh 10-second idle tolerance timer
      if (idleResetTimerRef.current !== null) {
        window.clearTimeout(idleResetTimerRef.current);
      }
      idleResetTimerRef.current = window.setTimeout(() => {
        setAccumulatedInput('');
        setLastAttemptChar('');
        setLastAttemptStatus('idle');
      }, 10000); // 10 seconds of generous breathing room between letters

      if (incoming === nextExpectedLetter) {
        const nextAccumulated = accumulatedInput + incoming;
        setAccumulatedInput(nextAccumulated);
        setLastAttemptChar(incoming);
        setLastAttemptStatus('idle');

        if (nextAccumulated === target) {
          triggerSuccess();
        }
        return;
      } else {
        // Tolerant failure: user keyed the wrong letter for the current position
        // Mark as wrong, but DO NOT wipe out previously correct letters!
        setLastAttemptChar(incoming);
        setLastAttemptStatus('wrong');
        setStreak(0);
        return;
      }
    }

    // 3. Single-character mismatch
    setLastAttemptChar(incoming);
    setLastAttemptStatus('wrong');
    setStreak(0);
  }, [lastDecodedSignal, activeChallenge.target, isSuccess, accumulatedInput, triggerSuccess]);

  const handleListen = () => {
    morseAudio.playMorse(activeChallenge.code, wpm);
  };

  const handleResetScore = () => {
    if (advanceTimerRef.current !== null) {
      window.clearTimeout(advanceTimerRef.current);
      advanceTimerRef.current = null;
    }
    if (idleResetTimerRef.current !== null) {
      window.clearTimeout(idleResetTimerRef.current);
      idleResetTimerRef.current = null;
    }
    setScore(0);
    setStreak(0);
    setCurrentIndex(0);
    setAccumulatedInput('');
    setLastAttemptChar('');
    setIsSuccess(false);
    setLastAttemptStatus('idle');
    lastProcessedSignalIdRef.current = lastDecodedSignal?.id ?? null;
  };

  // Compute active letter Morse hint when playing multi-letter words
  const isMultiLetter = activeChallenge.target.length > 1;
  const currentLetterNeeded = isMultiLetter ? activeChallenge.target[accumulatedInput.length] : null;
  const currentLetterMorse = currentLetterNeeded ? CHAR_TO_MORSE.get(currentLetterNeeded) || '' : '';

  return (
    <div className="bg-white rounded-2xl border border-slate-200/90 shadow-sm p-6">
      {/* Header with Level Selector and Scores */}
      <div className="flex flex-col md:flex-row items-start md:items-center justify-between gap-4 pb-5 border-b border-slate-100">
        <div>
          <div className="flex items-center gap-2">
            <span className="w-2.5 h-2.5 rounded-full bg-rs-green" />
            <h3 className="text-lg font-heading text-slate-900 font-extrabold tracking-tight">
              {t.trainerTitle}
            </h3>
          </div>
          <p className="text-xs text-slate-500 mt-0.5">{t.trainerDesc}</p>
        </div>

        {/* Level Selector */}
        <div className="flex items-center gap-2 flex-wrap">
          <select
            value={level}
            onChange={(e) => {
              const newLvl = e.target.value as TrainerLevel;
              setLevel(newLvl);
              setCurrentIndex(0);
              setAccumulatedInput('');
              setLastAttemptChar('');
              setIsSuccess(false);
              setLastAttemptStatus('idle');
              lastProcessedSignalIdRef.current = lastDecodedSignal?.id ?? null;
              if (newLvl === 'dictionary') {
                setDictionaryChallenges(generateDictionaryChallenges(lang));
              }
            }}
            className="text-xs font-semibold bg-slate-50 border border-slate-200 rounded-lg px-3 py-1.5 text-slate-700 focus:outline-hidden focus:ring-2 focus:ring-rs-purple/40"
          >
            <option value="basics">{t.levelBasics}</option>
            <option value="scout">{t.levelScout}</option>
            <option value="swedish">{t.levelSwedish}</option>
            <option value="scout_cw">{t.levelRadio}</option>
            <option value="dictionary">{t.levelDictionary}</option>
          </select>

          {/* Score & Streak Counter */}
          <div className="flex items-center gap-3 bg-slate-50 px-3 py-1.5 rounded-lg border border-slate-200 text-xs font-mono">
            <div className="flex items-center gap-1 text-slate-700">
              <Trophy className="w-3.5 h-3.5 text-amber-500" />
              <span>{score}</span>
            </div>
            <div className="flex items-center gap-1 text-slate-700">
              <Flame className="w-3.5 h-3.5 text-rose-500" />
              <span>{streak}</span>
            </div>
            <button
              onClick={handleResetScore}
              title="Återställ poäng"
              className="text-slate-400 hover:text-slate-600 ml-1"
            >
              <RotateCcw className="w-3 h-3" />
            </button>
          </div>
        </div>
      </div>

      {/* Target Challenge Display */}
      <div className="py-8 flex flex-col items-center justify-center text-center">
        <span className="text-xs uppercase tracking-widest font-mono text-slate-400 font-bold mb-2">
          {t.targetCharacter}
        </span>

        {/* Big Target Character or Multi-Letter Progress Box */}
        {!isMultiLetter ? (
          <div className="relative mb-3">
            <div
              className={`w-24 h-24 sm:w-28 sm:h-28 rounded-2xl flex items-center justify-center border-2 transition-all duration-200 ${
                isSuccess
                  ? 'bg-emerald-50 border-emerald-500 text-emerald-700 ring-4 ring-emerald-100 scale-105 shadow-md'
                  : lastAttemptStatus === 'wrong'
                  ? 'bg-rose-50/50 border-rose-300 text-slate-900'
                  : 'bg-gradient-to-b from-purple-50/50 to-white border-rs-purple/30 text-slate-900 shadow-sm'
              }`}
            >
              <span className="text-4xl sm:text-5xl font-heading font-black tracking-tight">
                {activeChallenge.target}
              </span>
            </div>

            {isSuccess && (
              <div className="absolute -top-2 -right-2 bg-emerald-500 text-white p-1 rounded-full shadow-md animate-bounce">
                <CheckCircle2 className="w-5 h-5" />
              </div>
            )}
          </div>
        ) : (
          /* Multi-Letter Word Display with Visual Letter Slots */
          <div className="relative mb-3">
            <div className="flex items-center justify-center gap-1.5 sm:gap-2.5 flex-wrap max-w-md">
              {activeChallenge.target.split('').map((letter, idx) => {
                const typedLetter = accumulatedInput[idx];
                const isCurrent = idx === accumulatedInput.length && !isSuccess;
                const isDone = idx < accumulatedInput.length;

                return (
                  <div
                    key={idx}
                    className={`w-12 h-16 sm:w-14 sm:h-18 rounded-xl flex flex-col items-center justify-center border-2 transition-all duration-150 ${
                      isSuccess || isDone
                        ? 'bg-emerald-50 border-emerald-500 text-emerald-700 shadow-xs ring-1 ring-emerald-200'
                        : isCurrent
                        ? lastAttemptStatus === 'wrong'
                          ? 'bg-rose-50 border-rose-400 text-rose-700 ring-2 ring-rose-200 shadow-xs'
                          : 'bg-purple-50/70 border-rs-purple text-rs-purple ring-2 ring-rs-purple/30 shadow-xs scale-105'
                        : 'bg-slate-50 border-slate-200 text-slate-400'
                    }`}
                  >
                    <span className="text-2xl sm:text-3xl font-heading font-black leading-none">
                      {letter}
                    </span>
                    <span className="text-[10px] font-mono mt-1 font-bold">
                      {isDone ? '✓' : isCurrent ? 'TX' : idx + 1}
                    </span>
                  </div>
                );
              })}
            </div>

            {isSuccess && (
              <div className="absolute -top-3 -right-3 bg-emerald-500 text-white p-1 rounded-full shadow-md animate-bounce">
                <CheckCircle2 className="w-5 h-5" />
              </div>
            )}
          </div>
        )}

        {/* Target Morse Pattern */}
        <div className="flex items-center gap-2 mb-2 flex-wrap justify-center">
          <span className="font-mono text-lg sm:text-2xl font-black text-rs-purple tracking-widest px-3 py-1 bg-purple-50 rounded-lg border border-purple-100">
            {activeChallenge.code}
          </span>
          <button
            onClick={handleListen}
            className="p-2 rounded-lg bg-slate-100 text-slate-700 hover:bg-rs-purple hover:text-white transition-colors"
            title={t.listenTarget}
          >
            <Volume2 className="w-4 h-4" />
          </button>
        </div>

        {/* Multi-letter active letter guide */}
        {isMultiLetter && currentLetterNeeded && !isSuccess && (
          <div className="mb-2 px-3 py-1 rounded-full bg-slate-100 border border-slate-200 text-xs font-mono text-slate-700 flex items-center gap-2">
            <span>Nästa bokstav: <strong className="text-rs-purple">{currentLetterNeeded}</strong> ({currentLetterMorse})</span>
          </div>
        )}

        {/* Hint text */}
        <p className="text-xs text-slate-500 max-w-sm mb-4">
          {lang === 'sv' ? activeChallenge.hintSv : activeChallenge.hintEn}
        </p>

        {/* Live input feedback indicator with reset button for words */}
        <div className="flex items-center gap-2 text-xs font-mono">
          <span className="text-slate-400">{t.yourInput}</span>
          <span className="px-2.5 py-0.5 rounded bg-slate-100 font-bold text-slate-800 min-w-[36px] text-center border border-slate-200">
            {isMultiLetter ? (
              accumulatedInput ? (
                <span>
                  <span className="text-rs-purple font-bold">{accumulatedInput}</span>
                  {currentBuffer && (
                    <span className="text-amber-500 font-bold ml-1.5">[{currentBuffer}]</span>
                  )}
                </span>
              ) : currentBuffer ? (
                <span className="text-amber-500 font-bold">{currentBuffer}</span>
              ) : (
                lastAttemptChar || '—'
              )
            ) : currentBuffer ? (
              <span className="text-amber-500 font-bold">{currentBuffer}</span>
            ) : (
              lastAttemptChar || '—'
            )}
          </span>
          {isMultiLetter && accumulatedInput.length > 0 && !isSuccess && (
            <button
              onClick={handleResetWord}
              title="Rensa påbörjat ord"
              className="text-[11px] text-slate-400 hover:text-rose-500 flex items-center gap-0.5 underline ml-1"
            >
              <RotateCcw className="w-3 h-3" />
              <span>Rensa ord</span>
            </button>
          )}
        </div>

        {/* Status prompt with 2-second visual countdown */}
        <div className="mt-4 min-h-[36px] flex flex-col items-center justify-center">
          {isSuccess ? (
            <div className="flex flex-col items-center gap-1.5 animate-in fade-in">
              <span className="text-xs font-bold text-emerald-600 flex items-center gap-1.5">
                <CheckCircle2 className="w-4 h-4 text-emerald-500" />
                {isLastInLevel
                  ? (level === 'dictionary'
                      ? (lang === 'sv' ? 'Rätt! Nya ord om 2 sekunder...' : 'Correct! New words in 2 seconds...')
                      : (lang === 'sv' ? 'Rätt! Går till nästa nivå om 2 sekunder...' : 'Correct! Advancing to next level in 2 seconds...'))
                  : (lang === 'sv' ? 'Rätt! Nästa tecken om 2 sekunder...' : 'Correct! Next target in 2 seconds...')}
              </span>
              <div className="w-44 h-1.5 bg-emerald-100 rounded-full overflow-hidden">
                <div
                  className="h-full bg-emerald-500 rounded-full"
                  style={{
                    animation: 'progress2s 2000ms linear forwards',
                  }}
                />
              </div>
            </div>
          ) : lastAttemptStatus === 'wrong' ? (
            <span className="text-xs font-medium text-rose-500 animate-in fade-in">
              {isMultiLetter
                ? (lang === 'sv' ? 'Fel tecken för denna position. Prova igen!' : 'Incorrect letter for this position. Try again!')
                : t.tryAgain}
            </span>
          ) : (
            <span className="text-xs text-slate-400">
              {lang === 'sv'
                ? 'Sänd tecknet med tangentbordet (Shift/Mellanslag) eller telegrafnyckeln.'
                : 'Transmit the character using keyboard (Shift/Space) or the telegraph key.'}
            </span>
          )}
        </div>
      </div>

      {/* Action Footer */}
      <div className="pt-4 border-t border-slate-100 flex flex-wrap items-center justify-between gap-3">
        <div className="flex items-center gap-2">
          <button
            onClick={prevAction}
            className="px-2.5 py-1.5 text-xs font-semibold text-slate-700 bg-slate-100 hover:bg-slate-200 rounded-lg transition-colors flex items-center gap-1 shadow-2xs"
            title={lang === 'sv' ? 'Föregående tecken / ord (Vänsterpil ←)' : 'Previous target (Left arrow ←)'}
          >
            <ChevronLeft className="w-3.5 h-3.5" />
            <span className="hidden sm:inline">{t.prevChallenge}</span>
          </button>
          <div className="text-xs text-slate-400 font-mono px-1">
            {currentIndex + 1} / {challenges.length}
          </div>
          <button
            onClick={advanceAction}
            className={`px-3.5 py-1.5 text-xs font-semibold text-white rounded-lg transition-all flex items-center gap-1.5 shadow-xs ${
              isLastInLevel
                ? 'bg-rs-green hover:bg-[#2e6e0f] ring-2 ring-rs-green/30 font-bold'
                : 'bg-rs-purple hover:bg-rs-purple-dark'
            }`}
            title={
              isLastInLevel
                ? (level === 'dictionary'
                    ? (lang === 'sv' ? 'Slumpa nya ord och repetera nivå 5' : 'Draw new words and repeat level 5')
                    : (lang === 'sv' ? 'Gå till nästa nivå' : 'Go to next level'))
                : (lang === 'sv' ? 'Nästa tecken / ord (Högerpil →)' : 'Next target (Right arrow →)')
            }
          >
            <span>{isLastInLevel ? (level === 'dictionary' ? t.newWords : t.nextLevel) : t.nextChallenge}</span>
            {isLastInLevel && level === 'dictionary' ? (
              <RefreshCw className="w-3.5 h-3.5" />
            ) : (
              <ChevronRight className="w-3.5 h-3.5" />
            )}
          </button>
        </div>

        <div className="flex items-center gap-2">
          {/* Arrow navigation shortcut hint */}
          <div
            className="hidden sm:flex items-center gap-1 text-[11px] text-slate-400 font-mono mr-1 bg-slate-50 border border-slate-200 px-2 py-1 rounded-md"
            title={t.keyboardNavHint}
          >
            <kbd className="px-1.5 py-0.5 bg-white border border-slate-300 rounded text-[10px] text-slate-600 shadow-2xs font-semibold">←</kbd>
            <kbd className="px-1.5 py-0.5 bg-white border border-slate-300 rounded text-[10px] text-slate-600 shadow-2xs font-semibold">→</kbd>
          </div>

          {level === 'dictionary' && (
            <button
              onClick={() => {
                setDictionaryChallenges(generateDictionaryChallenges(lang));
                setCurrentIndex(0);
                setAccumulatedInput('');
                setLastAttemptChar('');
                setIsSuccess(false);
                setLastAttemptStatus('idle');
                lastProcessedSignalIdRef.current = lastDecodedSignal?.id ?? null;
              }}
              className="px-2.5 py-1.5 text-xs font-semibold text-slate-600 bg-slate-100 hover:bg-slate-200 rounded-lg transition-colors flex items-center gap-1"
              title="Slumpa nya ordboksord"
            >
              <RefreshCw className="w-3 h-3" />
              <span className="hidden sm:inline">Nya ord</span>
            </button>
          )}
          <button
            onClick={handleListen}
            className="px-3 py-1.5 text-xs font-semibold text-slate-700 bg-slate-100 hover:bg-slate-200 rounded-lg transition-colors flex items-center gap-1.5"
          >
            <Volume2 className="w-3.5 h-3.5" />
            <span>{t.listenTarget}</span>
          </button>
        </div>
      </div>
    </div>
  );
};

