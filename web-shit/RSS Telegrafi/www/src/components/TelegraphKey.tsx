import React from 'react';
import { KeyChoice } from '../types/morse';
import { translations } from '../locales/translations';

interface TelegraphKeyProps {
  isKeyDown: boolean;
  currentToneDuration: number;
  ditDurationMs: number;
  dahThresholdMs: number;
  keyChoice?: KeyChoice;
  lang: 'sv' | 'en';
  onKeyStart: () => void;
  onKeyEnd: () => void;
}

export const TelegraphKey: React.FC<TelegraphKeyProps> = ({
  isKeyDown,
  currentToneDuration,
  ditDurationMs,
  dahThresholdMs,
  lang,
  onKeyStart,
  onKeyEnd,
}) => {
  const t = translations[lang];

  // Calculate if current press is dit or dah so far
  const isDahSoFar = currentToneDuration >= dahThresholdMs;
  const pulseType = isKeyDown ? (isDahSoFar ? '— Dah' : '• Dit') : null;

  return (
    <div className="flex flex-col items-center select-none w-full">
      {/* Top status bar above the key */}
      <div className="w-full flex items-center justify-between px-2 mb-3">
        <div className="flex items-center gap-2">
          {/* TX LED indicator */}
          <div
            className={`w-3.5 h-3.5 rounded-full transition-all duration-75 flex items-center justify-center ${
              isKeyDown
                ? 'bg-rose-500 shadow-[0_0_12px_rgba(244,63,94,0.9)] ring-2 ring-rose-300'
                : 'bg-slate-300 ring-1 ring-slate-400/40'
            }`}
          />
          <span
            className={`text-xs font-mono font-semibold tracking-wider uppercase transition-colors ${
              isKeyDown ? 'text-rose-600 font-bold' : 'text-slate-500'
            }`}
          >
            {isKeyDown ? t.statusKeying : t.statusReady}
          </span>
        </div>

        {/* Live element detector */}
        <div className="h-6 flex items-center">
          {isKeyDown && (
            <div className="flex items-center gap-2 px-2.5 py-0.5 rounded bg-slate-900 text-white font-mono text-xs font-bold animate-pulse">
              <span>{pulseType}</span>
              <span className="text-slate-400 font-normal tabular-nums">
                {currentToneDuration}ms
              </span>
            </div>
          )}
        </div>
      </div>

      {/* Physical straight key interactive apparatus */}
      <div
        role="button"
        tabIndex={0}
        aria-label={t.pressKeyPrompt}
        onMouseDown={(e) => {
          e.preventDefault();
          onKeyStart();
        }}
        onMouseUp={(e) => {
          e.preventDefault();
          onKeyEnd();
        }}
        onMouseLeave={() => {
          if (isKeyDown) onKeyEnd();
        }}
        onTouchStart={(e) => {
          e.preventDefault();
          onKeyStart();
        }}
        onTouchEnd={(e) => {
          e.preventDefault();
          onKeyEnd();
        }}
        onTouchCancel={() => {
          if (isKeyDown) onKeyEnd();
        }}
        className={`w-full max-w-xl group relative cursor-pointer touch-none select-none rounded-xl border transition-all duration-100 ${
          isKeyDown
            ? 'bg-gradient-to-b from-[#551076]/10 to-[#621388]/15 border-rs-purple shadow-md ring-2 ring-rs-purple/30'
            : 'bg-gradient-to-b from-white to-slate-100/90 border-slate-200/90 shadow-sm hover:border-slate-300'
        } p-6 sm:p-8 flex flex-col items-center justify-center min-h-[220px]`}
      >
        {/* Subtle grid pattern / telegraph chassis background */}
        <div className="absolute inset-0 rounded-xl overflow-hidden pointer-events-none opacity-40">
          <div className="w-full h-full bg-[radial-gradient(#621388_0.75px,transparent_0.75px)] [background-size:14px_14px] opacity-15" />
        </div>

        {/* Morse Straight Key Graphic Illustration */}
        <div className="relative w-64 h-24 mb-4 flex items-center justify-center">
          {/* Base plate */}
          <div className="absolute bottom-2 left-4 right-4 h-4 bg-gradient-to-r from-stone-800 via-stone-700 to-stone-900 rounded-sm shadow-inner border-t border-stone-600" />
          
          {/* Brass contacts on base */}
          <div className="absolute bottom-6 left-12 w-6 h-3 bg-amber-400 rounded-t-sm border border-amber-600 shadow" />
          <div className="absolute bottom-6 right-16 w-8 h-4 bg-stone-500 rounded-t-sm border border-stone-600" />

          {/* Spring under key */}
          <div className="absolute bottom-6 left-28 w-4 h-6 flex flex-col justify-between items-center opacity-80">
            <div className="w-3 h-1 bg-stone-400 rounded-full" />
            <div className="w-3 h-1 bg-stone-400 rounded-full" />
            <div className="w-3 h-1 bg-stone-400 rounded-full" />
          </div>

          {/* Lever Arm (Tilts downward when pressed) */}
          <div
            className={`absolute top-6 left-8 right-10 h-3.5 bg-gradient-to-r from-amber-500 via-amber-400 to-amber-600 rounded-sm shadow border border-amber-600 origin-right transition-transform duration-75 flex items-center ${
              isKeyDown ? 'rotate-2 translate-y-1' : '-rotate-1'
            }`}
          >
            {/* Front contact point */}
            <div
              className={`absolute -bottom-2 left-4 w-4 h-3 bg-amber-300 rounded-b-sm border border-amber-500 transition-colors ${
                isKeyDown ? 'bg-amber-200 ring-2 ring-yellow-300 shadow-[0_0_8px_gold]' : ''
              }`}
            />

            {/* Black telegraph knob / button */}
            <div
              className={`absolute -top-6 -left-3 w-12 h-10 rounded-full bg-gradient-to-b from-stone-800 via-stone-900 to-black border-2 border-stone-700 shadow-lg flex items-center justify-center transition-transform ${
                isKeyDown ? 'scale-95' : 'hover:scale-105'
              }`}
            >
              <div className="w-8 h-6 rounded-full bg-stone-700/50 border border-stone-600/60" />
            </div>

            {/* Pivot fulcrum screw */}
            <div className="absolute -top-2 right-6 w-5 h-7 bg-stone-700 rounded-t-sm border border-stone-900 shadow" />
          </div>

          {/* Spark effect when active */}
          {isKeyDown && (
            <div className="absolute bottom-8 left-14 w-2 h-2 bg-yellow-300 rounded-full animate-ping pointer-events-none" />
          )}
        </div>

        {/* Action Prompt */}
        <div className="text-center relative z-10">
          <p className="text-base sm:text-lg font-heading text-slate-800 font-bold mb-1">
            {isKeyDown ? t.statusKeying : t.pressKeyPrompt}
          </p>
          <p className="text-xs text-slate-500 max-w-sm">
            {t.keyHint}
          </p>
        </div>

        {/* Timing gauge indicator at bottom of key card */}
        <div className="w-full max-w-xs mt-4 pt-3 border-t border-slate-200/80 flex items-center justify-between text-[11px] text-slate-400 font-mono">
          <span>{t.ditLength}: ~{ditDurationMs}ms</span>
          <span className="text-slate-300">|</span>
          <span>{t.dahThreshold}: &gt;{dahThresholdMs}ms</span>
        </div>
      </div>
    </div>
  );
};
