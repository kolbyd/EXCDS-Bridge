import * as z from "zod";
import {
  TRAINING_LOBBY_ALPHABET,
  TRAINING_LOBBY_CODE_LENGTH,
} from "./code";

export const TRAINING_SIGNAL_MAX_BYTES = 16_384;

export const trainingLobbyCodeSchema = z
  .string()
  .trim()
  .toUpperCase()
  .regex(
    new RegExp(
      `^[${TRAINING_LOBBY_ALPHABET}]{${TRAINING_LOBBY_CODE_LENGTH}}$`
    )
  );

export const trainingRoleSchema = z.enum([
  "instructor",
  "student",
  "controller",
]);

export const trainingCreateSchema = z.object({
  code: trainingLobbyCodeSchema,
});

export const trainingJoinSchema = z.object({
  code: trainingLobbyCodeSchema,
  role: trainingRoleSchema,
  callsign: z.string().trim().min(1).max(32).optional(),
  cjs: z.string().trim().min(1).max(16).optional(),
});

export const trainingSignalSchema = z.object({
  to: z.string().trim().min(1).max(64),
  data: z.unknown(),
});

export const trainingCreatedSchema = z.object({
  code: trainingLobbyCodeSchema,
  peerId: z.string().min(1),
});

export const trainingJoinedSchema = z.object({
  code: trainingLobbyCodeSchema,
  peerId: z.string().min(1),
  hostId: z.string().min(1),
  role: trainingRoleSchema,
});

export const trainingPeerJoinedSchema = z.object({
  peerId: z.string().min(1),
  role: trainingRoleSchema,
  callsign: z.string().min(1).max(32),
  cjs: z.string().min(1).max(16),
});

export const trainingPeerLeftSchema = z.object({
  peerId: z.string().min(1),
});

export const trainingRelayedSignalSchema = z.object({
  from: z.string().min(1),
  data: z.unknown(),
});

export const trainingErrorSchema = z.object({
  error: z.string().min(1).max(200),
});
