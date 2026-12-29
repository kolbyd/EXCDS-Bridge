import {
  VAATS_INIT_EVENTS,
  isAllowedVaatsClientEvent,
} from "./events";
import {
  MAX_AIRPORTS_INIT_BYTES,
  MAX_AIRPORTS_UPDATE_BYTES,
  MAX_FLIGHTPLAN_BYTES,
  parseStringPayload,
} from "./sanitize";
import {
  MAX_AWF_SECTOR_BYTES,
  MAX_FLOW_BYTES,
  MAX_INFO_BYTES,
  MAX_PRESENCE_BYTES,
  MAX_SASS_SPACER_BYTES,
  MAX_STRIPS_BYTES,
  MAX_TMU_BYTES,
  MAX_VOICE_BYTES,
  airportsInitSchema,
  airportsSnapshotListSchema,
  airportsUpdateSchema,
  authCidSchema,
  authProfileSchema,
  awfSnapshotListSchema,
  awfUpdateSchema,
  flightplanRouteSchema,
  flightplanScratchpadSchema,
  flowSnapshotSchema,
  flowUpdateSchema,
  infoSnapshotListSchema,
  infoUpdateSchema,
  presenceSnapshotSchema,
  presenceUpdateSchema,
  sassSpacerSnapshotListSchema,
  sassSpacerUpdateSchema,
  stripSnapshotSchema,
  stripsSnapshotListSchema,
  stripsUpdateSchema,
  syncErrorSchema,
  tmuSnapshotSchema,
  tmuUpdateSchema,
  voiceControllerListSchema,
  voiceInboundSignalSchema,
  voiceRxSchema,
  voiceSignalSchema,
  voiceTxRejectedSchema,
  voiceTxSchema,
} from "./schemas";

const parseJson = (
  raw: string
): { ok: true; value: unknown } | { ok: false; error: string } => {
  try {
    return { ok: true, value: JSON.parse(raw) };
  } catch {
    return { ok: false, error: "Invalid JSON" };
  }
};

const asJsonValue = (
  data: unknown
): { ok: true; value: unknown } | { ok: false; error: string } => {
  if (typeof data === "string") return parseJson(data);
  if (data === undefined || data === null || data === "") {
    return { ok: true, value: {} };
  }
  return { ok: true, value: data };
};

const WRITE_LIMITS: Record<string, number> = {
  "airports:init": MAX_AIRPORTS_INIT_BYTES,
  "airports:update": MAX_AIRPORTS_UPDATE_BYTES,
  "flightplan:updateScratchpad": MAX_FLIGHTPLAN_BYTES,
  "flightplan:updateRoute": MAX_FLIGHTPLAN_BYTES,
  "sass:spacer:init": MAX_SASS_SPACER_BYTES,
  "sass:spacer:update": MAX_SASS_SPACER_BYTES,
  "awf:init": MAX_AWF_SECTOR_BYTES,
  "awf:update": MAX_AWF_SECTOR_BYTES,
  "strips:init": MAX_STRIPS_BYTES,
  "strips:update": MAX_STRIPS_BYTES,
  "info:init": MAX_INFO_BYTES,
  "info:update": MAX_INFO_BYTES,
  "flow:init": MAX_FLOW_BYTES,
  "flow:update": MAX_FLOW_BYTES,
  "tmu:init": MAX_TMU_BYTES,
  "tmu:update": MAX_TMU_BYTES,
  "presence:init": MAX_PRESENCE_BYTES,
  "presence:update": MAX_PRESENCE_BYTES,
  "voice:controllerList": MAX_VOICE_BYTES,
  "voice:txStart": MAX_VOICE_BYTES,
  "voice:txEnd": MAX_VOICE_BYTES,
  "voice:signal": MAX_VOICE_BYTES,
};

const WRITE_SCHEMAS: Record<string, { safeParse: (value: unknown) => { success: boolean; error?: { message: string } } }> =
  {
    "airports:init": airportsInitSchema,
    "airports:update": airportsUpdateSchema,
    "flightplan:updateScratchpad": flightplanScratchpadSchema,
    "flightplan:updateRoute": flightplanRouteSchema,
    "sass:spacer:update": sassSpacerUpdateSchema,
    "awf:update": awfUpdateSchema,
    "strips:update": stripsUpdateSchema,
    "info:update": infoUpdateSchema,
    "flow:update": flowUpdateSchema,
    "tmu:update": tmuUpdateSchema,
    "presence:update": presenceUpdateSchema,
    "voice:controllerList": voiceControllerListSchema,
    "voice:txStart": voiceTxSchema,
    "voice:txEnd": voiceTxSchema,
    "voice:signal": voiceSignalSchema,
    "auth:profile": authProfileSchema,
  };

export const parseVaatsClientEmit = (
  event: string,
  data: unknown
): { ok: true; data: unknown } | { ok: false; error: string } => {
  if (!isAllowedVaatsClientEvent(event)) {
    return { ok: false, error: `Unknown VAATS event ${event}` };
  }
  if (event.startsWith("casino:") || event === "airspace:scheduleUpdate") {
    return { ok: true, data };
  }
  if (event === "heartbeat:ping") {
    return { ok: true, data };
  }
  if (VAATS_INIT_EVENTS.has(event)) {
    if (data === undefined || data === null || data === "") {
      return { ok: true, data };
    }
  }

  const limit = WRITE_LIMITS[event];
  if (limit && typeof data === "string" && data.length > limit) {
    return { ok: false, error: `${event} payload exceeds ${limit} bytes` };
  }

  const schema = WRITE_SCHEMAS[event];
  if (!schema) return { ok: true, data };

  const parsedJson = asJsonValue(data);
  if (parsedJson.ok === false) return parsedJson;
  const parsed = schema.safeParse(parsedJson.value);
  if (!parsed.success) {
    return {
      ok: false,
      error: parsed.error?.message ?? `${event} failed validation`,
    };
  }
  return { ok: true, data };
};

const inboundJson = (data: unknown): unknown => {
  if (typeof data === "string") {
    try {
      return JSON.parse(data);
    } catch {
      return data;
    }
  }
  return data;
};

export const parseVaatsServerEvent = (
  event: string,
  data: unknown
): { ok: true; data: unknown } | { ok: false; error: string } => {
  const value = inboundJson(data);
  const fail = (message: string) => ({ ok: false as const, error: message });

  switch (event) {
    case "airports:update": {
      const parsed = airportsSnapshotListSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "strips:update": {
      const parsed = stripsSnapshotListSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "info:update": {
      const parsed = infoSnapshotListSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "flow:update": {
      const parsed = flowSnapshotSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "tmu:update": {
      const parsed = tmuSnapshotSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "presence:update": {
      const parsed = presenceSnapshotSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "sass:spacer:update": {
      const parsed = sassSpacerSnapshotListSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "awf:update": {
      const parsed = awfSnapshotListSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "flightplan:updateScratchpad": {
      const parsed = flightplanScratchpadSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "flightplan:updateRoute": {
      const parsed = flightplanRouteSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "sync:error": {
      const parsed = syncErrorSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "auth:cid": {
      const parsed = authCidSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "voice:rxStart":
    case "voice:rxEnd": {
      const parsed = voiceRxSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "voice:txRejected": {
      const parsed = voiceTxRejectedSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    case "voice:signal": {
      const parsed = voiceInboundSignalSchema.safeParse(value);
      return parsed.success ? { ok: true, data: parsed.data } : fail(parsed.error.message);
    }
    default:
      return { ok: true, data };
  }
};

export { parseStringPayload, stripSnapshotSchema };
