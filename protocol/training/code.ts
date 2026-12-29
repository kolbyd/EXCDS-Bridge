export const TRAINING_LOBBY_ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
export const TRAINING_LOBBY_CODE_LENGTH = 6;
export const TRAINING_NAMESPACE = "/training";

const CODE_PATTERN = new RegExp(
  `^[${TRAINING_LOBBY_ALPHABET}]{${TRAINING_LOBBY_CODE_LENGTH}}$`
);

export const normalizeTrainingLobbyCode = (value: unknown): string | null => {
  if (typeof value !== "string") return null;
  const code = value.trim().toUpperCase().replace(/\s+/g, "");
  return CODE_PATTERN.test(code) ? code : null;
};

export const generateTrainingLobbyCode = (
  random: () => number = Math.random
): string => {
  let code = "";
  for (let i = 0; i < TRAINING_LOBBY_CODE_LENGTH; i += 1) {
    const index = Math.floor(random() * TRAINING_LOBBY_ALPHABET.length);
    code += TRAINING_LOBBY_ALPHABET[index];
  }
  return code;
};

export const trainingLobbyRoom = (code: string): string =>
  `train-${code.toLowerCase()}`;
