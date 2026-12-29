import React, { useState } from 'react';
import { MORSE_TABLE } from '../utils/morseDecoder';
import { morseAudio } from '../utils/audio';
import { translations } from '../locales/translations';
import { Volume2, X, Search } from 'lucide-react';

interface MorseAlphabetModalProps {
  isOpen: boolean;
  onClose: () => void;
  lang: 'sv' | 'en';
  wpm: number;
}

export const MorseAlphabetModal: React.FC<MorseAlphabetModalProps> = ({
  isOpen,
  onClose,
  lang,
  wpm,
}) => {
  const t = translations[lang];
  const [activeCategory, setActiveCategory] = useState<string>('all');
  const [searchQuery, setSearchQuery] = useState<string>('');
  const [playingChar, setPlayingChar] = useState<string | null>(null);

  if (!isOpen) return null;

  const categories = [
    { id: 'all', label: t.tabAll },
    { id: 'swedish', label: t.tabSwedish },
    { id: 'letters', label: t.tabLetters },
    { id: 'numbers', label: t.tabNumbers },
    { id: 'punctuation', label: t.tabPunctuation },
    { id: 'prosigns', label: t.tabProsigns },
  ];

  const filteredItems = MORSE_TABLE.filter((item) => {
    const matchesCategory =
      activeCategory === 'all' || item.category === activeCategory;
    const query = searchQuery.trim().toLowerCase();
    if (!query) return matchesCategory;

    const matchesChar = item.char.toLowerCase().includes(query);
    const matchesCode = item.code.includes(query);
    const matchesPhonetic =
      (lang === 'sv' ? item.phoneticSv : item.phoneticEn)
        ?.toLowerCase()
        .includes(query) || false;
    const matchesDesc =
      (lang === 'sv' ? item.descriptionSv : item.descriptionEn)
        ?.toLowerCase()
        .includes(query) || false;

    return matchesCategory && (matchesChar || matchesCode || matchesPhonetic || matchesDesc);
  });

  const handlePlayChar = async (item: typeof MORSE_TABLE[0]) => {
    setPlayingChar(item.char);
    await morseAudio.playMorse(item.code, wpm);
    setPlayingChar(null);
  };

  return (
    <div
      className="fixed inset-0 z-50 flex items-center justify-center p-3 sm:p-6 bg-slate-900/60 backdrop-blur-xs animate-in fade-in duration-150"
      onClick={onClose}
    >
      <div
        className="bg-white rounded-2xl shadow-2xl border border-slate-200 w-full max-w-4xl max-h-[90vh] flex flex-col overflow-hidden"
        onClick={(e) => e.stopPropagation()}
      >
        {/* Modal Header */}
        <div className="px-6 py-5 border-b border-slate-100 flex items-center justify-between bg-gradient-to-r from-slate-50 via-white to-purple-50/40">
          <div>
            <div className="flex items-center gap-2">
              <span className="w-2.5 h-2.5 rounded-full bg-rs-purple" />
              <h2 className="text-xl sm:text-2xl font-heading text-slate-900 font-extrabold tracking-tight">
                {t.alphabetModalTitle}
              </h2>
            </div>
            <p className="text-xs sm:text-sm text-slate-500 mt-1">
              {t.alphabetModalSubtitle}
            </p>
          </div>
          <button
            onClick={onClose}
            className="p-2 rounded-lg text-slate-400 hover:text-slate-700 hover:bg-slate-100 transition-colors"
            aria-label={t.close}
          >
            <X className="w-5 h-5" />
          </button>
        </div>

        {/* Search & Category Filter bar */}
        <div className="px-6 py-3 border-b border-slate-100 bg-white flex flex-col sm:flex-row gap-3 items-stretch sm:items-center justify-between">
          {/* Category Tabs */}
          <div className="flex items-center gap-1 overflow-x-auto pb-1 sm:pb-0 scrollbar-none">
            {categories.map((cat) => (
              <button
                key={cat.id}
                onClick={() => setActiveCategory(cat.id)}
                className={`px-3 py-1.5 text-xs font-semibold rounded-lg whitespace-nowrap transition-all ${
                  activeCategory === cat.id
                    ? 'bg-rs-purple text-white shadow-xs'
                    : 'text-slate-600 hover:bg-slate-100'
                }`}
              >
                {cat.label}
              </button>
            ))}
          </div>

          {/* Search box */}
          <div className="relative min-w-[200px]">
            <Search className="w-4 h-4 text-slate-400 absolute left-3 top-1/2 -translate-y-1/2" />
            <input
              type="text"
              value={searchQuery}
              onChange={(e) => setSearchQuery(e.target.value)}
              placeholder={t.searchPlaceholder}
              className="w-full pl-9 pr-3 py-1.5 text-xs bg-slate-50 border border-slate-200 rounded-lg focus:outline-hidden focus:ring-2 focus:ring-rs-purple/40 focus:border-rs-purple"
            />
          </div>
        </div>

        {/* Table Content Grid */}
        <div className="p-6 overflow-y-auto flex-1 bg-slate-50/50">
          <div className="grid grid-cols-2 sm:grid-cols-3 md:grid-cols-4 lg:grid-cols-5 gap-2.5">
            {filteredItems.map((item) => {
              const isPlaying = playingChar === item.char;
              const phonetic = lang === 'sv' ? item.phoneticSv : item.phoneticEn;
              const isSpecial = item.category === 'swedish' || item.category === 'prosigns';

              return (
                <div
                  key={`${item.char}-${item.code}`}
                  onClick={() => handlePlayChar(item)}
                  className={`group relative p-3 rounded-xl border cursor-pointer transition-all duration-150 flex flex-col justify-between ${
                    isPlaying
                      ? 'bg-purple-100/80 border-rs-purple ring-2 ring-rs-purple/40 shadow-sm'
                      : isSpecial
                      ? 'bg-purple-50/40 border-purple-200 hover:border-rs-purple hover:bg-white hover:shadow-xs'
                      : 'bg-white border-slate-200/80 hover:border-slate-300 hover:shadow-xs'
                  }`}
                >
                  <div className="flex items-start justify-between">
                    <span className="text-2xl font-heading font-extrabold text-slate-900 tracking-tight">
                      {item.char}
                    </span>
                    <button
                      type="button"
                      aria-label={`${t.playSample} ${item.char}`}
                      className={`p-1 rounded-md transition-colors ${
                        isPlaying
                          ? 'text-rs-purple bg-purple-200/70'
                          : 'text-slate-400 group-hover:text-rs-purple group-hover:bg-purple-50'
                      }`}
                    >
                      <Volume2 className="w-4 h-4" />
                    </button>
                  </div>

                  {/* Morse Code Rhythm */}
                  <div className="mt-2">
                    <div className="font-mono text-base font-bold text-rs-purple tracking-widest break-all">
                      {item.code}
                    </div>
                    {phonetic && (
                      <div className="text-[11px] text-slate-500 font-medium mt-0.5 truncate">
                        {phonetic}
                      </div>
                    )}
                    {item.descriptionSv && (
                      <div className="text-[10px] text-slate-400 mt-0.5 line-clamp-1">
                        {lang === 'sv' ? item.descriptionSv : item.descriptionEn}
                      </div>
                    )}
                  </div>
                </div>
              );
            })}
          </div>

          {filteredItems.length === 0 && (
            <div className="py-12 text-center text-slate-400 text-sm">
              Inga tecken matchade din sökning.
            </div>
          )}
        </div>

        {/* Modal Footer */}
        <div className="px-6 py-4 border-t border-slate-100 bg-white flex items-center justify-between text-xs text-slate-500">
          <span>{filteredItems.length} tecken i listan</span>
          <button
            onClick={onClose}
            className="px-4 py-2 bg-slate-900 text-white font-semibold text-xs rounded-lg hover:bg-slate-800 transition-colors"
          >
            {t.close}
          </button>
        </div>
      </div>
    </div>
  );
};
