import * as z from "zod";
import {
  EUROSCOPE_BRIDGE_HOST,
  EUROSCOPE_BRIDGE_PORT,
  EUROSCOPE_BRIDGE_VERSION,
} from "../version";

export {
  EUROSCOPE_BRIDGE_HOST,
  EUROSCOPE_BRIDGE_PORT,
  EUROSCOPE_BRIDGE_VERSION,
};

/** Read-only / refresh commands — fire-and-forget (no mutator ack). */
export const EUROSCOPE_READ_ONLY_COMMANDS = new Set([
  "REQUEST_ALL_FP_DATA",
  "REQUEST_FP_DATA_CALLSIGN",
  "REQUEST_FP_DATA_DESTINATION",
]);

/**
 * Tracking / handoff — fire-and-forget. Rely on FP_CTRL_UPDATE echo and
 * BRIDGE_COMMAND_REJECTED; Socket.IO acks from the C++ client are unreliable.
 */
export const EUROSCOPE_FIRE_AND_FORGET_COMMANDS = new Set([
  "UPDATE_TRACKING_STATUS",
  "ACCEPT_HANDOFF",
  "REFUSE_HANDOFF",
  "HANDOFF_TARGET",
]);

export const bridgeCommandAckSchema = z
  .object({
    callsign: z.string().optional(),
    modified: z.boolean().optional(),
    reason: z.string().optional(),
    message: z.string().optional(),
    squawk: z.string().optional(),
  })
  .passthrough();

export type BridgeCommandAck = z.infer<typeof bridgeCommandAckSchema>;

export const isBridgeAckFailure = (ack: unknown): BridgeCommandAck | null => {
  const payload = Array.isArray(ack) ? ack[0] : ack;
  const parsed = bridgeCommandAckSchema.safeParse(payload);
  if (!parsed.success) return null;
  if (parsed.data.modified === false) return parsed.data;
  return null;
};

export const bridgeStatusSchema = z
  .object({
    plugin_version: z.string().optional(),
    callsign: z.string().optional(),
    facility: z.union([z.string(), z.number()]).optional(),
    connection: z.union([z.string(), z.number(), z.boolean()]).optional(),
    cid: z.string().optional(),
    euroscope_version: z.string().optional(),
    plugins: z.unknown().optional(),
  })
  .passthrough();

export type BridgeStatus = z.infer<typeof bridgeStatusSchema>;

export const bridgeCommandRejectedSchema = z.object({
  callsign: z.string().optional().default(""),
  event: z.string().optional().default(""),
  message: z.string().optional().default(""),
});

export type BridgeCommandRejected = z.infer<typeof bridgeCommandRejectedSchema>;

const flightPlanLikeSchema = z
  .object({
    callsign: z.string().min(1),
  })
  .passthrough();

const radarLikeSchema = z
  .object({
    id: z.union([z.string(), z.number()]).optional(),
    general: z
      .object({
        callsign: z.string().optional(),
      })
      .passthrough()
      .optional(),
  })
  .passthrough();

const controllerLikeSchema = z
  .object({
    callsign: z.string().optional(),
    cjs: z.string().optional(),
    frequency: z.union([z.string(), z.number()]).optional(),
  })
  .passthrough();

const chatLikeSchema = z
  .object({
    sender: z.string().optional(),
    channel: z.string().optional(),
    message: z.string().optional(),
    type: z.string().optional(),
  })
  .passthrough();

const planeLikeSchema = z
  .object({
    callsign: z.string().min(1),
    type: z.string().optional(),
    livery: z.string().optional(),
  })
  .passthrough();

const controllerDisconnectSchema = z
  .object({
    callsign: z.string().min(1),
    cjs: z.string().optional(),
  })
  .passthrough();

export const parseBridgeInboundEvent = (
  event: string,
  data: unknown
): { ok: true; data: unknown } | { ok: false; error: string } => {
  if (event === "STATUS") {
    const parsed = bridgeStatusSchema.safeParse(data);
    return parsed.success
      ? { ok: true, data: parsed.data }
      : { ok: false, error: parsed.error.message };
  }

  if (event === "BRIDGE_COMMAND_REJECTED") {
    const parsed = bridgeCommandRejectedSchema.safeParse(data);
    return parsed.success
      ? { ok: true, data: parsed.data }
      : { ok: false, error: parsed.error.message };
  }

  if (event === "CONNECTED") {
    if (data === "true" || data === "false" || typeof data === "boolean") {
      return { ok: true, data };
    }
    return { ok: false, error: "CONNECTED payload must be true/false" };
  }

  if (
    event === "MASS_SEND_FP_DATA" ||
    event === "SEND_FP_DATA" ||
    event === "FP_PLAN_UPDATE" ||
    event === "FP_CTRL_UPDATE" ||
    event === "FP_STRIP_PUSHED"
  ) {
    const items = Array.isArray(data) ? data : [data];
    for (const item of items) {
      const parsed = flightPlanLikeSchema.safeParse(item);
      if (!parsed.success) {
        return { ok: false, error: `${event} payload missing callsign` };
      }
    }
    return { ok: true, data };
  }

  if (
    event === "SEND_RT_DATA" ||
    event === "SEND_RT_POS_UPDATE_DATA" ||
    event === "MASS_SEND_RT_DATA"
  ) {
    const items = Array.isArray(data) ? data : [data];
    for (const item of items) {
      if (typeof item === "string" || typeof item === "number") continue;
      const parsed = radarLikeSchema.safeParse(item);
      if (!parsed.success) {
        return { ok: false, error: `${event} payload is not a radar record` };
      }
      if (!parsed.data.id && !parsed.data.general?.callsign) {
        return { ok: false, error: `${event} payload missing id/callsign` };
      }
    }
    return { ok: true, data };
  }

  if (event === "FP_DISCONNECT") {
    if (!data || typeof data !== "object") {
      return { ok: false, error: "FP_DISCONNECT payload must be an object" };
    }
    return { ok: true, data };
  }

  if (event === "SEND_CTRLR_DATA") {
    if (!Array.isArray(data)) {
      return { ok: false, error: "SEND_CTRLR_DATA payload must be an array" };
    }
    for (const item of data) {
      const parsed = controllerLikeSchema.safeParse(item);
      if (!parsed.success) {
        return { ok: false, error: "SEND_CTRLR_DATA item is not a controller record" };
      }
    }
    return { ok: true, data };
  }

  if (event === "RT_CORRELATION_UPDATE") {
    if (typeof data === "string" || typeof data === "number") {
      return { ok: true, data };
    }
    const parsed = radarLikeSchema.safeParse(data);
    if (!parsed.success) {
      return { ok: false, error: "RT_CORRELATION_UPDATE payload is not a radar record" };
    }
    if (!parsed.data.id && !parsed.data.general?.callsign) {
      return { ok: false, error: "RT_CORRELATION_UPDATE payload missing id/callsign" };
    }
    return { ok: true, data };
  }

  if (event === "SEND_CHAT_DATA") {
    const parsed = chatLikeSchema.safeParse(data);
    if (!parsed.success) {
      return { ok: false, error: "SEND_CHAT_DATA payload must be an object" };
    }
    if (!parsed.data.sender && !parsed.data.message) {
      return { ok: false, error: "SEND_CHAT_DATA payload missing sender/message" };
    }
    return { ok: true, data };
  }

  if (event === "SEND_PLANE_DATA") {
    const parsed = planeLikeSchema.safeParse(data);
    return parsed.success
      ? { ok: true, data }
      : { ok: false, error: "SEND_PLANE_DATA payload missing callsign" };
  }

  if (event === "CTRLR_DISCONNECT") {
    const parsed = controllerDisconnectSchema.safeParse(data);
    return parsed.success
      ? { ok: true, data }
      : { ok: false, error: "CTRLR_DISCONNECT payload missing callsign" };
  }

  return { ok: true, data };
};
