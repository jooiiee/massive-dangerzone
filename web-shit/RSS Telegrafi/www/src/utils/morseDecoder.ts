import { MorseItem } from '../types/morse';

export const MORSE_TABLE: MorseItem[] = [
  // Swedish national letters
  { char: 'Å', code: '.--.-', phoneticSv: 'Åke', phoneticEn: 'A-ring', category: 'swedish', descriptionSv: 'A med ring', descriptionEn: 'A with ring' },
  { char: 'Ä', code: '.-.-', phoneticSv: 'Ärlig', phoneticEn: 'A-diaeresis', category: 'swedish', descriptionSv: 'A med prickar', descriptionEn: 'A with umlaut' },
  { char: 'Ö', code: '---.', phoneticSv: 'Östen', phoneticEn: 'O-diaeresis', category: 'swedish', descriptionSv: 'O med prickar', descriptionEn: 'O with umlaut' },
  { char: 'É', code: '..-..', phoneticSv: 'E-accent', phoneticEn: 'E-acute', category: 'swedish', descriptionSv: 'E med accent', descriptionEn: 'E with acute' },

  // Standard Letters A-Z
  { char: 'A', code: '.-', phoneticSv: 'Adam', phoneticEn: 'Alfa', category: 'letters' },
  { char: 'B', code: '-...', phoneticSv: 'Bertil', phoneticEn: 'Bravo', category: 'letters' },
  { char: 'C', code: '-.-.', phoneticSv: 'Caesar', phoneticEn: 'Charlie', category: 'letters' },
  { char: 'D', code: '-..', phoneticSv: 'David', phoneticEn: 'Delta', category: 'letters' },
  { char: 'E', code: '.', phoneticSv: 'Erik', phoneticEn: 'Echo', category: 'letters' },
  { char: 'F', code: '..-.', phoneticSv: 'Filip', phoneticEn: 'Foxtrot', category: 'letters' },
  { char: 'G', code: '--.', phoneticSv: 'Gustav', phoneticEn: 'Golf', category: 'letters' },
  { char: 'H', code: '....', phoneticSv: 'Helge', phoneticEn: 'Hotel', category: 'letters' },
  { char: 'I', code: '..', phoneticSv: 'Ivar', phoneticEn: 'India', category: 'letters' },
  { char: 'J', code: '.---', phoneticSv: 'Johan', phoneticEn: 'Juliett', category: 'letters' },
  { char: 'K', code: '-.-', phoneticSv: 'Kalle', phoneticEn: 'Kilo', category: 'letters' },
  { char: 'L', code: '.-..', phoneticSv: 'Ludvig', phoneticEn: 'Lima', category: 'letters' },
  { char: 'M', code: '--', phoneticSv: 'Martin', phoneticEn: 'Mike', category: 'letters' },
  { char: 'N', code: '-.', phoneticSv: 'Niklas', phoneticEn: 'November', category: 'letters' },
  { char: 'O', code: '---', phoneticSv: 'Olof', phoneticEn: 'Oscar', category: 'letters' },
  { char: 'P', code: '.--.', phoneticSv: 'Petter', phoneticEn: 'Papa', category: 'letters' },
  { char: 'Q', code: '--.-', phoneticSv: 'Qvintus', phoneticEn: 'Quebec', category: 'letters' },
  { char: 'R', code: '.-.', phoneticSv: 'Rudolf', phoneticEn: 'Romeo', category: 'letters' },
  { char: 'S', code: '...', phoneticSv: 'Sigurd', phoneticEn: 'Sierra', category: 'letters' },
  { char: 'T', code: '-', phoneticSv: 'Tore', phoneticEn: 'Tango', category: 'letters' },
  { char: 'U', code: '..-', phoneticSv: 'Urban', phoneticEn: 'Uniform', category: 'letters' },
  { char: 'V', code: '...-', phoneticSv: 'Viktor', phoneticEn: 'Victor', category: 'letters' },
  { char: 'W', code: '.--', phoneticSv: 'Wilhelm', phoneticEn: 'Whiskey', category: 'letters' },
  { char: 'X', code: '-..-', phoneticSv: 'Xerxes', phoneticEn: 'X-ray', category: 'letters' },
  { char: 'Y', code: '-.--', phoneticSv: 'Yngve', phoneticEn: 'Yankee', category: 'letters' },
  { char: 'Z', code: '--..', phoneticSv: 'Zäta', phoneticEn: 'Zulu', category: 'letters' },

  // Numbers 0-9
  { char: '0', code: '-----', phoneticSv: 'Nolla', phoneticEn: 'Zero', category: 'numbers' },
  { char: '1', code: '.----', phoneticSv: 'Ett', phoneticEn: 'One', category: 'numbers' },
  { char: '2', code: '..---', phoneticSv: 'Två', phoneticEn: 'Two', category: 'numbers' },
  { char: '3', code: '...--', phoneticSv: 'Tre', phoneticEn: 'Three', category: 'numbers' },
  { char: '4', code: '....-', phoneticSv: 'Fyra', phoneticEn: 'Four', category: 'numbers' },
  { char: '5', code: '.....', phoneticSv: 'Fem', phoneticEn: 'Five', category: 'numbers' },
  { char: '6', code: '-....', phoneticSv: 'Sex', phoneticEn: 'Six', category: 'numbers' },
  { char: '7', code: '--...', phoneticSv: 'Sju', phoneticEn: 'Seven', category: 'numbers' },
  { char: '8', code: '---..', phoneticSv: 'Åtta', phoneticEn: 'Eight', category: 'numbers' },
  { char: '9', code: '----.', phoneticSv: 'Nio', phoneticEn: 'Nine', category: 'numbers' },

  // Punctuation
  { char: '.', code: '.-.-.-', category: 'punctuation', descriptionSv: 'Punkt', descriptionEn: 'Full stop / period' },
  { char: ',', code: '--..--', category: 'punctuation', descriptionSv: 'Kommatecken', descriptionEn: 'Comma' },
  { char: '?', code: '..--..', category: 'punctuation', descriptionSv: 'Frågetecken', descriptionEn: 'Question mark' },
  { char: '/', code: '-..-.', category: 'punctuation', descriptionSv: 'Snedstreck (Slash / Bråkstreck)', descriptionEn: 'Slash' },
  { char: '=', code: '-...-', category: 'punctuation', descriptionSv: 'Likamedtecken / Paus', descriptionEn: 'Equals sign' },
  { char: '-', code: '-....-', category: 'punctuation', descriptionSv: 'Bindestreck', descriptionEn: 'Hyphen / Minus' },
  { char: '@', code: '.--.-.', category: 'punctuation', descriptionSv: 'Snabel-a (At sign)', descriptionEn: 'At sign' },
  { char: '(', code: '-.--.', category: 'punctuation', descriptionSv: 'Vänsterparentes', descriptionEn: 'Open parenthesis' },
  { char: ')', code: '-.--.-', category: 'punctuation', descriptionSv: 'Högerparentes', descriptionEn: 'Close parenthesis' },
  { char: ':', code: '---...', category: 'punctuation', descriptionSv: 'Kolon', descriptionEn: 'Colon' },

  // Prosigns & Amateur radio shortcuts
  { char: 'AR', code: '.-.-.', category: 'prosigns', descriptionSv: 'Slut på sändning (End of transmission)', descriptionEn: 'End of transmission' },
  { char: 'SK', code: '...-.-', category: 'prosigns', descriptionSv: 'Slut på kontakt (End of contact / Silent Key)', descriptionEn: 'End of contact' },
  { char: 'BT', code: '-...-', category: 'prosigns', descriptionSv: 'Nytt stycke / paus (Break)', descriptionEn: 'Break / new paragraph' },
  { char: 'SOS', code: '...---...', category: 'prosigns', descriptionSv: 'Internationell nödsignal', descriptionEn: 'Distress call' },
  { char: 'HH', code: '........', category: 'prosigns', descriptionSv: 'Rättning / Felskrivning (Error - 8 dits)', descriptionEn: 'Error signal (8 dits)' }
];

// Mapping lookup tables
export const CHAR_TO_MORSE = new Map<string, string>();
export const MORSE_TO_CHAR = new Map<string, string>();

MORSE_TABLE.forEach((item) => {
  CHAR_TO_MORSE.set(item.char.toUpperCase(), item.code);
  // Also support lowercase
  CHAR_TO_MORSE.set(item.char.toLowerCase(), item.code);
  // In reverse, store upper
  if (!MORSE_TO_CHAR.has(item.code)) {
    MORSE_TO_CHAR.set(item.code, item.char);
  }
});

// Also support slashed zero Ø as '0'
CHAR_TO_MORSE.set('Ø', '-----');
CHAR_TO_MORSE.set('ø', '-----');

/**
 * Decode a morse sequence (e.g. ".-") into a character.
 * If unknown, returns "?".
 */
export function decodeMorseChar(code: string): string {
  const trimmed = code.trim();
  if (!trimmed) return '';
  return MORSE_TO_CHAR.get(trimmed) || '?';
}

/**
 * Decode a space-separated morse string into readable text.
 * Slash '/' or multiple spaces represent word breaks.
 */
export function decodeMorseString(morseStr: string): string {
  // Support either / or 3+ spaces for word boundaries
  const words = morseStr.split(/\s*\/\s*|\s{3,}/);
  return words
    .map((w) =>
      w
        .trim()
        .split(/\s+/)
        .map((code) => decodeMorseChar(code))
        .join('')
    )
    .join(' ');
}

/**
 * Encode a string to Morse code.
 * Words separated by ' / '.
 */
export function encodeStringToMorse(text: string): string {
  return text
    .toUpperCase()
    .trim()
    .split(/\s+/)
    .map((word) =>
      Array.from(word)
        .map((char) => CHAR_TO_MORSE.get(char) || '')
        .filter(Boolean)
        .join(' ')
    )
    .join(' / ');
}

/**
 * Timing math based on PARIS standard:
 * In standard CW, the word "PARIS" is exactly 50 units (dits) long.
 * Unit duration in ms = 1200 / WPM.
 */
export function getDitDurationMs(wpm: number): number {
  const clamped = Math.max(5, Math.min(45, wpm));
  return Math.round(1200 / clamped);
}
