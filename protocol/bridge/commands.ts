import * as z from "zod";
import { EUROSCOPE_READ_ONLY_COMMANDS } from "./protocol";

export const EUROSCOPE_BRIDGE_COMMANDS = [
  "UPDATE_ALTITUDE",
  "UPDATE_SCRATCHPAD",
  "UPDATE_STATUS",
  "UPDATE_TRACKING_STATUS",
  "UPDATE_SPEED",
  "UPDATE_TIME",
  "UPDATE_DEPARTURE_TIME",
  "UPDATE_DIRECT",
  "UPDATE_ROUTE",
  "UPDATE_FLIGHT_PLAN",
  "UPDATE_SQUAWK",
  "UPDATE_ANNOTATION",
  "SYNC_ANNOTATIONS",
  "UPDATE_AIRCRAFT_STATE",
  "UPDATE_COMM_TYPE",
  "NEW_FLIGHT_PLAN",
  "UPDATE_POSITIONS",
  "HANDOFF_TARGET",
  "ACCEPT_HANDOFF",
  "REFUSE_HANDOFF",
  "ACCEPT_COORD",
  "REFUSE_COORD",
  "INITIATE_COORDINATION",
  "CORRELATE_TARGET",
  "DECORRELATE_TARGET",
  "PUSH_FLIGHT_STRIP",
  "SEND_PDC",
  "SEND_FREQ_MESSAGE",
  "SEND_RAW_MESSAGE",
  "REQUEST_ALL_FP_DATA",
  "REQUEST_FP_DATA_CALLSIGN",
  "REQUEST_FP_DATA_DESTINATION",
] as const;

export type EuroScopeBridgeCommand = (typeof EUROSCOPE_BRIDGE_COMMANDS)[number];

export const EUROSCOPE_BRIDGE_EVENTS = [
  "CONNECTED",
  "STATUS",
  "SEND_CTRLR_DATA",
  "MASS_SEND_FP_DATA",
  "SEND_FP_DATA",
  "MASS_SEND_RT_DATA",
  "SEND_RT_DATA",
  "SEND_RT_POS_UPDATE_DATA",
  "RT_CORRELATION_UPDATE",
  "FP_PLAN_UPDATE",
  "FP_CTRL_UPDATE",
  "FP_STRIP_PUSHED",
  "FP_DISCONNECT",
  "SEND_CHAT_DATA",
  "SEND_PLANE_DATA",
  "CTRLR_DISCONNECT",
  "BRIDGE_COMMAND_REJECTED",
] as const;

const commandSet = new Set<string>(EUROSCOPE_BRIDGE_COMMANDS);

const COMMANDS_WITHOUT_CALLSIGN = new Set<string>([
  "REQUEST_ALL_FP_DATA",
  "REQUEST_FP_DATA_DESTINATION",
  "SEND_RAW_MESSAGE",
]);

const RAW_MESSAGE_PATTERNS = [
  /^\.wallop\b[\x20-\x7E]{0,180}$/i,
  /^\/[\x20-\x7E]{1,180}$/,
  /^\.point\s+[A-Za-z0-9_/-]{1,16}$/i,
  /^\.correlate\s+\S+\s+[A-Z0-9]{2,16}$/i,
];

export const isAllowedRawEuroScopeMessage = (value: unknown): boolean => {
  if (typeof value !== "string") return false;
  const trimmed = value.trim();
  return RAW_MESSAGE_PATTERNS.some((pattern) => pattern.test(trimmed));
};

export const isReadOnlyBridgeCommand = (id: string): boolean =>
  EUROSCOPE_READ_ONLY_COMMANDS.has(id) || id.startsWith("REQUEST_");

const commandSchema = z
  .object({
    id: z.enum(EUROSCOPE_BRIDGE_COMMANDS),
    callsign: z.string().min(1).max(32).optional(),
    value: z.unknown().optional(),
  })
  .passthrough();

export const parseBridgeCommand = (
  data: unknown
):
  | { ok: true; command: z.infer<typeof commandSchema> }
  | { ok: false; error: string } => {
  const parsed = commandSchema.safeParse(data);
  if (!parsed.success) {
    return { ok: false, error: parsed.error.message };
  }
  if (!commandSet.has(parsed.data.id)) {
    return { ok: false, error: `Unknown bridge command ${parsed.data.id}` };
  }
  if (
    !COMMANDS_WITHOUT_CALLSIGN.has(parsed.data.id) &&
    parsed.data.id !== "REQUEST_FP_DATA_CALLSIGN" &&
    !parsed.data.callsign
  ) {
    return { ok: false, error: `${parsed.data.id} requires callsign` };
  }
  if (
    parsed.data.id === "REQUEST_FP_DATA_CALLSIGN" &&
    !parsed.data.callsign &&
    parsed.data.value == null
  ) {
    return { ok: false, error: "REQUEST_FP_DATA_CALLSIGN requires callsign" };
  }
  if (
    parsed.data.id === "SEND_RAW_MESSAGE" &&
    !isAllowedRawEuroScopeMessage(parsed.data.value)
  ) {
    return {
      ok: false,
      error: "SEND_RAW_MESSAGE value is not an allowed EuroScope command",
    };
  }
  return { ok: true, command: parsed.data };
};

export const bridgeCommandRequiredKeys = (
  id: EuroScopeBridgeCommand
): string[] => {
  if (COMMANDS_WITHOUT_CALLSIGN.has(id)) {
    return id === "SEND_RAW_MESSAGE" ? ["value"] : [];
  }
  if (id === "REQUEST_FP_DATA_CALLSIGN") return ["callsign"];
  return ["callsign"];
};
