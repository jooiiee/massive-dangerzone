import React from 'react';
import { translations } from '../locales/translations';
import { BookOpen, Home } from 'lucide-react';
import { LOGO_SRC } from '../assets/logo';

interface TopNavProps {
  lang: 'sv' | 'en';
  onToggleLang: (lang: 'sv' | 'en') => void;
  onOpenAlphabetModal: () => void;
  activeTab: 'free' | 'trainer' | 'player';
  onChangeTab: (tab: 'free' | 'trainer' | 'player') => void;
}

export const TopNav: React.FC<TopNavProps> = ({
  lang,
  onToggleLang,
  onOpenAlphabetModal,
  activeTab,
  onChangeTab,
}) => {
  const t = translations[lang];

  return (
    <header className="sticky top-0 z-40 w-full bg-white/95 backdrop-blur-md border-b border-slate-200/90 shadow-2xs">
      <div className="max-w-7xl mx-auto px-4 sm:px-6 h-18 flex items-center justify-between gap-4">
        {/* Zone 1: Home icon + Official Logo */}
        <div className="flex items-center gap-2 sm:gap-3">
          {/* House icon matching logo height to link back to the application */}
          <a
            href="/"
            onClick={(e) => {
              if (!e.ctrlKey && !e.metaKey && !e.shiftKey) {
                e.preventDefault();
                onChangeTab('free');
                window.scrollTo({ top: 0, behavior: 'smooth' });
              }
            }}
            className="flex items-center justify-center p-1.5 sm:p-2 text-slate-700 hover:text-rs-purple hover:bg-slate-100 rounded-xl transition-all focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-rs-purple focus-visible:ring-offset-2 active:scale-95"
            title={lang === 'sv' ? 'Hem (Tillbaka till appen)' : 'Home (Back to app)'}
            aria-label={lang === 'sv' ? 'Hem' : 'Home'}
          >
            <Home className="h-[46px] w-[46px] sm:h-[50px] sm:w-[50px] stroke-[2.2]" />
          </a>

          {/* Logo linking to https://radioscouter.se/ */}
          <a
            href="https://radioscouter.se/"
            target="_blank"
            rel="noopener noreferrer"
            className="flex items-center group transition-transform active:scale-98"
            title="RadioScouter i Stockholm - SCØUT"
          >
            <img
              src={LOGO_SRC}
              alt="RadioScouter i Stockholm - SCØUT"
              className="h-10 sm:h-11 w-auto object-contain"
            />
          </a>
        </div>

        {/* Zone 2: Navigation links / tabs */}
        <nav className="hidden md:flex items-center gap-1.5 bg-slate-100/80 p-1 rounded-xl">
          <button
            onClick={() => onChangeTab('free')}
            className={`px-3.5 py-1.5 text-xs font-semibold rounded-lg transition-all ${
              activeTab === 'free'
                ? 'bg-white text-rs-purple shadow-xs'
                : 'text-slate-600 hover:text-slate-900'
            }`}
          >
            {t.tabFreeKeying}
          </button>
          <button
            onClick={() => onChangeTab('trainer')}
            className={`px-3.5 py-1.5 text-xs font-semibold rounded-lg transition-all ${
              activeTab === 'trainer'
                ? 'bg-white text-rs-purple shadow-xs'
                : 'text-slate-600 hover:text-slate-900'
            }`}
          >
            {t.tabTrainer}
          </button>
          <button
            onClick={() => onChangeTab('player')}
            className={`px-3.5 py-1.5 text-xs font-semibold rounded-lg transition-all ${
              activeTab === 'player'
                ? 'bg-white text-rs-purple shadow-xs'
                : 'text-slate-600 hover:text-slate-900'
            }`}
          >
            {t.tabTextToCw}
          </button>
        </nav>

        {/* Zone 3: CW Alphabet Button + Flag Language Toggle in Upper Corner */}
        <div className="flex items-center gap-3">
          {/* Alphabet button */}
          <button
            onClick={onOpenAlphabetModal}
            className="px-3.5 py-2 text-xs font-semibold text-white bg-rs-purple hover:bg-rs-purple-dark rounded-xl transition-all shadow-xs flex items-center gap-2"
          >
            <BookOpen className="w-3.5 h-3.5" />
            <span className="hidden sm:inline">{t.alphabetButton}</span>
            <span className="sm:hidden">CW-Tabell</span>
          </button>

          {/* Bilingual Flag Selector in Upper Corner */}
          <div className="flex items-center bg-slate-100 p-1 rounded-xl border border-slate-200/80 gap-1">
            {/* Swedish Flag */}
            <button
              onClick={() => onToggleLang('sv')}
              aria-label="Svenska"
              title="Svenska"
              className={`flex items-center justify-center px-2 py-1 rounded-lg transition-all ${
                lang === 'sv'
                  ? 'bg-white shadow-xs ring-1 ring-slate-200'
                  : 'opacity-50 hover:opacity-100'
              }`}
            >
              <svg
                viewBox="0 0 16 10"
                className="w-5 h-3.5 rounded-xs shadow-2xs shrink-0"
                aria-hidden="true"
              >
                <rect width="16" height="10" fill="#005293" />
                <rect width="2" height="10" x="5" fill="#FECB00" />
                <rect width="16" height="2" y="4" fill="#FECB00" />
              </svg>
            </button>

            {/* British Flag (UK) */}
            <button
              onClick={() => onToggleLang('en')}
              aria-label="English"
              title="English"
              className={`flex items-center justify-center px-2 py-1 rounded-lg transition-all ${
                lang === 'en'
                  ? 'bg-white shadow-xs ring-1 ring-slate-200'
                  : 'opacity-50 hover:opacity-100'
              }`}
            >
              <svg
                viewBox="0 0 60 30"
                className="w-5 h-3.5 rounded-xs shadow-2xs shrink-0"
                aria-hidden="true"
              >
                <clipPath id="uk-flag">
                  <path d="M0,0 v30 h60 v-30 z" />
                </clipPath>
                <g clipPath="url(#uk-flag)">
                  <path d="M0,0 v30 h60 v-30 z" fill="#012169" />
                  <path d="M0,0 L60,30 M60,0 L0,30" stroke="#fff" strokeWidth="6" />
                  <path d="M0,0 L60,30 M60,0 L0,30" stroke="#C8102E" strokeWidth="4" />
                  <path d="M30,0 v30 M0,15 h60" stroke="#fff" strokeWidth="10" />
                  <path d="M30,0 v30 M0,15 h60" stroke="#C8102E" strokeWidth="6" />
                </g>
              </svg>
            </button>
          </div>
        </div>
      </div>
    </header>
  );
};
