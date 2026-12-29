export const SWEDISH_FRUITS = [
  "Äpple", "Päron", "Banan", "Appelsin", "Kiwi", 
  "Vindruva", "Persika", "Plommon", "Jordgubbe", "Hallon",
  "Blåbär", "Körsbär", "Ananas", "Melon", "Mango",
  "Citron", "Lime", "Papaya", "Granatäpple", "Fikon"
];

export const getRandomFruitName = () => {
  return SWEDISH_FRUITS[Math.floor(Math.random() * SWEDISH_FRUITS.length)];
};
