export type Language = 'sv' | 'en';

export type KeyChoice = 'both' | 'space' | 'shift';

export interface MorseItem {
  char: string;
  code: string;
  phoneticSv?: string;
  phoneticEn?: string;
  category: 'letters' | 'swedish' | 'numbers' | 'punctuation' | 'prosigns';
  descriptionSv?: string;
  descriptionEn?: string;
}

export type TrainerLevel = 'basics' | 'scout' | 'swedish' | 'scout_cw' | 'dictionary';

export interface DecodedSignal {
  char: string;
  id: number;
}

export interface TrainerChallenge {
  target: string;
  code: string;
  hintSv: string;
  hintEn: string;
}
