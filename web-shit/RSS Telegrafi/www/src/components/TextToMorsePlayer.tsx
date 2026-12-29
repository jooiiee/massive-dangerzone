import React, { useState } from 'react';
import { morseAudio } from '../utils/audio';
import { encodeStringToMorse } from '../utils/morseDecoder';
import { translations } from '../locales/translations';
import { Play, Square, Volume2, Radio } from 'lucide-react';

interface TextToMorsePlayerProps {
  wpm: number;
  lang: 'sv' | 'en';
}

export const TextToMorsePlayer: React.FC<TextToMorsePlayerProps> = ({ wpm, lang }) => {
  const t = translations[lang];
  const [inputText, setInputText] = useState('CQ CQ DE SCØUT PSE K');
  const [isPlaying, setIsPlaying] = useState(false);
  const [activeElementIndex, setActiveElementIndex] = useState<number | null>(null);

  const morseEncoded = encodeStringToMorse(inputText);

  const handlePlay = async () => {
    if (isPlaying) {
      morseAudio.abortPlayback();
      setIsPlaying(false);
      setActiveElementIndex(null);
      return;
    }

    if (!inputText.trim()) return;

    setIsPlaying(true);
    try {
      await morseAudio.playMorse(morseEncoded, wpm, (idx) => {
        setActiveElementIndex(idx);
      });
    } finally {
      setIsPlaying(false);
      setActiveElementIndex(null);
    }
  };

  const handleStop = () => {
    morseAudio.abortPlayback();
    setIsPlaying(false);
    setActiveElementIndex(null);
  };

  return (
    <div className="bg-white rounded-2xl border border-slate-200/90 shadow-sm p-6">
      <div className="flex items-center gap-2 mb-1">
        <span className="w-2.5 h-2.5 rounded-full bg-rs-teal" />
        <h3 className="text-lg font-heading text-slate-900 font-extrabold tracking-tight">
          {t.textToCwTitle}
        </h3>
      </div>
      <p className="text-xs text-slate-500 mb-5">{t.textToCwDesc}</p>

      {/* Text input area */}
      <div className="space-y-4">
        <div>
          <label className="block text-xs font-semibold text-slate-700 mb-1.5">
            {lang === 'sv' ? 'Mata in text för uppspelning' : 'Enter text for playback'}
          </label>
          <textarea
            value={inputText}
            onChange={(e) => setInputText(e.target.value.toUpperCase())}
            placeholder={t.inputPlaceholder}
            rows={3}
            className="w-full p-3 text-sm font-mono bg-slate-50 border border-slate-200 rounded-xl focus:outline-hidden focus:ring-2 focus:ring-rs-purple/40 focus:border-rs-purple uppercase tracking-wider"
          />
        </div>

        {/* Encoded Morse Stream with Real-time Element Highlight */}
        <div>
          <label className="block text-xs font-semibold text-slate-700 mb-1.5 flex items-center justify-between">
            <span>{lang === 'sv' ? 'Morse-kod (Genererad)' : 'Morse Code (Generated)'}</span>
            <span className="text-[11px] font-mono text-slate-400 font-normal">
              {morseEncoded.length} tecken
            </span>
          </label>
          <div className="p-3 bg-slate-900 rounded-xl font-mono text-sm tracking-widest text-slate-200 min-h-[56px] break-all leading-relaxed max-h-40 overflow-y-auto">
            {morseEncoded.split('').map((char, index) => {
              const isActive = activeElementIndex === index;
              return (
                <span
                  key={index}
                  className={`transition-colors duration-75 inline-block ${
                    isActive
                      ? 'bg-amber-400 text-black font-black px-1 rounded-sm scale-110 shadow-xs'
                      : char === '/'
                      ? 'text-rose-400 font-bold mx-1'
                      : 'text-purple-300'
                  }`}
                >
                  {char}
                </span>
              );
            })}
          </div>
        </div>

        {/* Playback Controls */}
        <div className="flex items-center justify-between pt-2">
          <div className="flex items-center gap-2">
            <button
              onClick={isPlaying ? handleStop : handlePlay}
              className={`px-5 py-2.5 rounded-xl font-semibold text-xs flex items-center gap-2 transition-all shadow-xs ${
                isPlaying
                  ? 'bg-rose-600 hover:bg-rose-700 text-white animate-pulse'
                  : 'bg-rs-purple hover:bg-rs-purple-dark text-white'
              }`}
            >
              {isPlaying ? (
                <>
                  <Square className="w-4 h-4 fill-white" />
                  <span>{t.stopCw}</span>
                </>
              ) : (
                <>
                  <Play className="w-4 h-4 fill-white" />
                  <span>{t.playCw}</span>
                </>
              )}
            </button>
          </div>

          <div className="text-xs text-slate-500 font-mono flex items-center gap-2">
            <Radio className="w-3.5 h-3.5 text-rs-teal" />
            <span>
              {wpm} WPM · ~{Math.round(1200 / wpm)}ms Dit
            </span>
          </div>
        </div>
      </div>
    </div>
  );
};
