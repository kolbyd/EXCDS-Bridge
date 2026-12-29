export const TRAINING_CLIENT_EVENTS = [
  "training:create",
  "training:join",
  "training:signal",
] as const;

export const TRAINING_SERVER_EVENTS = [
  "training:created",
  "training:joined",
  "training:peer-joined",
  "training:peer-left",
  "training:host-left",
  "training:signal",
  "training:error",
] as const;

export type TrainingClientEvent = (typeof TRAINING_CLIENT_EVENTS)[number];
export type TrainingServerEvent = (typeof TRAINING_SERVER_EVENTS)[number];
