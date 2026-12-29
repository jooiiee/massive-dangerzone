export const translations = {
  sv: {
    siteTitle: 'RadioScouter CW-Tränare',
    orgName: 'RadioScouter i Stockholm - SCØUT',
    subtitle: 'Telegrafi- och morsekodsträning i webbläsaren',
    tagline: 'Lär dig morsera med tangentbord eller pekskärm direkt i webbläsaren.',
    alphabetButton: 'CW-Alfabetet & Teckentabell',
    
    // Key Hint
    keyHint: 'Använd tangentbordets Mellanslag eller Shift (vänster/höger) – eller tryck på telegrafnyckeln nedan.',

    // Tabs
    tabFreeKeying: 'Fri Sändning',
    tabTrainer: 'Övningsläge & Utmaningar',
    tabTextToCw: 'Text till CW-Ljud',

    // Keyer Card
    keyerHeading: 'Telegrafnyckel (CW Keyer)',
    statusReady: 'Klar för sändning',
    statusKeying: 'SÄNDER TON (TX)',
    pressKeyPrompt: 'Håll ned Mellanslag / Shift för ton',
    ditDetected: 'Kort ton (Dit •)',
    dahDetected: 'Lång ton (Dah —)',
    spaceDetected: 'Mellanslag (Ordpaus)',
    
    // Output Screen
    decodedTextHeading: 'Mottaget & Avkodat Meddelande',
    currentBufferLabel: 'Pågående tecken',
    clearText: 'Rensa text',
    copyText: 'Kopiera',
    copiedText: 'Kopierat!',
    noTextYet: 'Börja sända med Shift eller Mellanslag så avkodas texten här i realtid...',

    // Controls
    controlsHeading: 'Radio- & Toninställningar',
    wpmSpeed: 'Hastighet (WPM)',
    wpmUnit: 'ord/minut',
    pitch: 'Tonfrekvens (Sidetone)',
    volume: 'Ljudvolym',
    mute: 'Ljud av',
    unmute: 'Ljud på',
    autoSpacing: 'Automatisk ordpaus',
    autoSpacingHint: 'Lägger automatiskt till mellanslag när du pausar länge i sändningen. Bokstäver avkodas alltid efter en kort paus.',
    ditLength: 'Dit-längd',
    dahThreshold: 'Dah-tröskel',

    // Trainer deck
    trainerTitle: 'Telegrafist-Utmaning',
    trainerDesc: 'Träna precision och takt. Appen presenterar ett tecken eller ord som du sänder.',
    levelBasics: 'Nivå 1: Grundtecken (E, T, I, M, A, N)',
    levelScout: 'Nivå 2: Scout-favoriter (S, O, H, 5, 0)',
    levelSwedish: 'Nivå 3: Svenska alfabetet (inkl. Å, Ä, Ö)',
    levelRadio: 'Nivå 4: Radioamatör-ord (SCØUT, CQ, 73, SOS, DE)',
    levelDictionary: 'Nivå 5: Slumpmässiga ordboksord',
    targetCharacter: 'Sänd detta:',
    targetCode: 'Morsetecken:',
    yourInput: 'Din sändning:',
    prevChallenge: 'Föregående',
    nextChallenge: 'Nästa tecken',
    nextLevel: 'Nästa nivå',
    newWords: 'Nya ord',
    keyboardNavHint: 'Piltangenter (← / →) för att byta tecken eller ord',
    skipChallenge: 'Hoppa över',
    correctMatch: 'Perfekt! Rätt tecken sänt.',
    score: 'Poäng',
    streak: 'I rad',
    tryAgain: 'Inte helt rätt. Försök igen eller lyssna på förlagan.',
    listenTarget: 'Lyssna på tecknet',

    // Text to CW
    textToCwTitle: 'Text till CW-Ljudgenerator',
    textToCwDesc: 'Skriv in valfri text och lyssna på hur den låter i Morse-kod. Bra för gehörsträning!',
    inputPlaceholder: 'T.ex. CQ CQ CQ DE SM0RS SCØUT PSE K',
    playCw: 'Spela upp CW',
    stopCw: 'Stoppa uppspelning',
    playing: 'Spelar upp...',

    // Modal
    alphabetModalTitle: 'CW-Alfabetet & Internationell Teckentabell',
    alphabetModalSubtitle: 'Klicka på valfritt tecken för att lyssna på hur det låter i morsekod.',
    tabAll: 'Alla tecken',
    tabLetters: 'Bokstäver (A–Z)',
    tabSwedish: 'Svenska bokstäver (Å, Ä, Ö, É)',
    tabNumbers: 'Siffror (0–9)',
    tabPunctuation: 'Skiljetecken',
    tabProsigns: 'Prosigns & Amatörradio',
    searchPlaceholder: 'Sök bokstav eller kod...',
    close: 'Stäng',
    playSample: 'Spela ton',

    // Footer
    footerAffiliation: 'Föreningen RadioScouter i Stockholm - SCØUT',
    footerColors: 'Profilfärger: Radioscout-lila (#621388), Brunröd (#882813), Grön (#398813), Blågrön (#137388)',
    footerLinks: 'Officiell hemsida: RadioScouter.se · E-post: info@radioscouter.se'
  },
  en: {
    siteTitle: 'RadioScouter CW Trainer',
    orgName: 'RadioScouter i Stockholm - SCØUT',
    subtitle: 'Browser-based CW & Telegraphy Training Station',
    tagline: 'Learn and practice Morse code with keyboard or touchscreen input in your browser.',
    alphabetButton: 'CW Alphabet & Code Chart',

    // Key Hint
    keyHint: 'Use your keyboard Spacebar or Shift (Left/Right) – or tap the telegraph key below.',

    // Tabs
    tabFreeKeying: 'Free Transmit',
    tabTrainer: 'Practice Challenges',
    tabTextToCw: 'Text to CW Audio',

    // Keyer Card
    keyerHeading: 'Telegraph Key (CW Keyer)',
    statusReady: 'Ready to Transmit',
    statusKeying: 'TRANSMITTING (TX)',
    pressKeyPrompt: 'Hold down Spacebar / Shift to generate tone',
    ditDetected: 'Short tone (Dit •)',
    dahDetected: 'Long tone (Dah —)',
    spaceDetected: 'Space (Word break)',

    // Output Screen
    decodedTextHeading: 'Decoded Morse Transmission',
    currentBufferLabel: 'Current Character Buffer',
    clearText: 'Clear Text',
    copyText: 'Copy',
    copiedText: 'Copied!',
    noTextYet: 'Start transmitting with Shift or Spacebar to decode Morse text in real time here...',

    // Controls
    controlsHeading: 'Radio & Audio Settings',
    wpmSpeed: 'Speed (WPM)',
    wpmUnit: 'words/minute',
    pitch: 'Sidetone Pitch',
    volume: 'Volume',
    mute: 'Mute',
    unmute: 'Unmute',
    autoSpacing: 'Auto Word Gap Detection',
    autoSpacingHint: 'Appends a space after 7 dits of silence. Letters are always committed after 3 dits.',
    ditLength: 'Dit Duration',
    dahThreshold: 'Dah Threshold',

    // Trainer deck
    trainerTitle: 'Telegraphist Challenge',
    trainerDesc: 'Train your rhythm and precision. The app presents a target character or word to key.',
    levelBasics: 'Level 1: Fundamentals (E, T, I, M, A, N)',
    levelScout: 'Level 2: Scout Favorites (S, O, H, 5, 0)',
    levelSwedish: 'Level 3: Full Alphabet & Swedish (Å, Ä, Ö)',
    levelRadio: 'Level 4: Amateur Radio Calls & Words (SCØUT, CQ, 73, SOS, DE)',
    levelDictionary: 'Level 5: Random Dictionary Words',
    targetCharacter: 'Send this:',
    targetCode: 'Morse Code:',
    yourInput: 'Your Input:',
    prevChallenge: 'Previous',
    nextChallenge: 'Next Target',
    nextLevel: 'Next Level',
    newWords: 'New Words',
    keyboardNavHint: 'Arrow keys (← / →) to move between targets',
    skipChallenge: 'Skip',
    correctMatch: 'Spot on! Correct transmission.',
    score: 'Score',
    streak: 'Streak',
    tryAgain: 'Not quite. Try again or listen to the sample audio.',
    listenTarget: 'Listen to Sample',

    // Text to CW
    textToCwTitle: 'Text to CW Morse Synthesizer',
    textToCwDesc: 'Enter any text and hear how it sounds in Morse code. Essential for ear training!',
    inputPlaceholder: 'E.g. CQ CQ CQ DE SM0RS SCØUT PSE K',
    playCw: 'Play CW Audio',
    stopCw: 'Stop Audio',
    playing: 'Playing...',

    // Modal
    alphabetModalTitle: 'CW Alphabet & International Code Table',
    alphabetModalSubtitle: 'Click on any character to hear its Morse code rhythm.',
    tabAll: 'All Characters',
    tabLetters: 'Letters (A–Z)',
    tabSwedish: 'Swedish National (Å, Ä, Ö, É)',
    tabNumbers: 'Numbers (0–9)',
    tabPunctuation: 'Punctuation',
    tabProsigns: 'Prosigns & Radio Codes',
    searchPlaceholder: 'Search character or code...',
    close: 'Close',
    playSample: 'Play Tone',

    // Footer
    footerAffiliation: 'Föreningen RadioScouter i Stockholm - SCØUT',
    footerColors: 'Profile colors: Scout Purple (#621388), Rust (#882813), Scout Green (#398813), Petrol (#137388)',
    footerLinks: 'Official website: RadioScouter.se · Contact: info@radioscouter.se'
  }
};
