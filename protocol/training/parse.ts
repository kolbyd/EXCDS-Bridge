import {
  TRAINING_SIGNAL_MAX_BYTES,
  trainingCreateSchema,
  trainingJoinSchema,
  trainingSignalSchema,
} from "./schemas";

const tooLarge = (value: unknown): boolean => {
  try {
    return JSON.stringify(value).length > TRAINING_SIGNAL_MAX_BYTES;
  } catch {
    return true;
  }
};

export const parseTrainingCreate = (raw: unknown) =>
  trainingCreateSchema.safeParse(raw);

export const parseTrainingJoin = (raw: unknown) =>
  trainingJoinSchema.safeParse(raw);

export const parseTrainingSignal = (raw: unknown) => {
  if (tooLarge(raw)) {
    return {
      success: false as const,
      error: { message: "Training signal is too large" },
    };
  }
  return trainingSignalSchema.safeParse(raw);
};
