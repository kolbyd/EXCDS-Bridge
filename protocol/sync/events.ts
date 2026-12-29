export const VAATS_CLIENT_EVENTS = [
  "airports:init",
  "airports:update",
  "flightplan:updateScratchpad",
  "flightplan:updateRoute",
  "sass:spacer:init",
  "sass:spacer:update",
  "awf:init",
  "awf:update",
  "strips:init",
  "strips:update",
  "info:init",
  "info:update",
  "flow:init",
  "flow:update",
  "tmu:init",
  "tmu:update",
  "presence:init",
  "presence:update",
  "voice:controllerList",
  "voice:txStart",
  "voice:txEnd",
  "voice:signal",
  "heartbeat:ping",
  "auth:profile",
  "airspace:scheduleUpdate",
] as const;

export type VaatsClientEvent = (typeof VAATS_CLIENT_EVENTS)[number];

export const VAATS_SERVER_EVENTS = [
  "airports:update",
  "flightplan:updateScratchpad",
  "flightplan:updateRoute",
  "sass:spacer:update",
  "awf:update",
  "strips:update",
  "info:update",
  "flow:update",
  "tmu:update",
  "presence:update",
  "voice:rxStart",
  "voice:rxEnd",
  "voice:txRejected",
  "voice:signal",
  "sync:error",
  "auth:cid",
  "heartbeat:pong",
  "airspace:scheduleUpdate",
] as const;

export const VAATS_INIT_EVENTS = new Set<string>([
  "airports:init",
  "sass:spacer:init",
  "awf:init",
  "strips:init",
  "info:init",
  "flow:init",
  "tmu:init",
  "presence:init",
]);

const clientEventSet = new Set<string>(VAATS_CLIENT_EVENTS);

export const isAllowedVaatsClientEvent = (event: string): boolean =>
  clientEventSet.has(event) || event.startsWith("casino:");

export const SYNC_ERROR_CODES = [
  "invalid_payload",
  "parse_error",
  "validation_error",
  "airport_not_found",
  "master_conflict",
  "table_full",
  "already_seated",
  "not_host",
  "not_seated",
  "missing_callsign",
  "not_your_turn",
  "invalid_action",
  "phase_error",
  "insufficient_chips",
  "cid_unverified",
  "cid_missing",
  "profile_mismatch",
  "profile_missing",
] as const;

export type SyncErrorCode = (typeof SYNC_ERROR_CODES)[number];
