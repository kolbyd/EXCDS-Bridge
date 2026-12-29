import * as z from "zod";
import {
  callsignSchema,
  cidSchema,
  controllerCallsignSchema,
  groundOverlayConfigIdSchema,
  icaoSchema,
  MAX_AIRPORTS_PER_INIT,
  MAX_RUNWAYS_PER_APT,
  PRINTABLE_ASCII,
  arrivalRunwaySchema,
  runwayNameSchema,
  runwayPendingSchema,
  sfiSchema,
} from "./sanitize";
import { SYNC_ERROR_CODES } from "./events";

export const MAX_STRIPS_BYTES = 256_000;
export const MAX_STRIPS_PER_AIRPORT = 500;
export const MAX_ORDER_CALLSIGNS = 500;
export const MAX_INFO_BYTES = 64_000;
export const MAX_NOTES_PER_AIRPORT = 60;
export const MAX_FLOW_BYTES = 32_000;
export const MAX_FLOW_PROGRAMS = 100;
export const MAX_TMU_BYTES = 32_000;
export const MAX_TMU_HISTORY = 80;
export const MAX_SASS_SPACER_BYTES = 32_000;
export const MAX_PENDING = 100;
export const MAX_ASSIGNED = 500;
export const MAX_PRESENCE_BYTES = 4_096;
export const MAX_VOICE_BYTES = 16_384;
export const MAX_CONTROLLER_CJS = 64;
export const MAX_AWF_SECTOR_BYTES = 16_000;
export const MAX_AWF_SECTORS_PER_ROOM = 200;

const bayNameSchema = z.string().max(32).regex(PRINTABLE_ASCII);
const printable120 = z.string().max(120).regex(PRINTABLE_ASCII);
const shortField = z.string().max(32).regex(PRINTABLE_ASCII);
const hhmmSchema = z.union([z.literal(""), z.string().regex(/^\d{4}$/)]);
const hhSchema = z.string().regex(/^\d{2}$/);

export const airportStatusSchema = z.union([
  z.literal(0),
  z.literal(1),
  z.literal(2),
]);

export const airportInitItemSchema = z.object({
  adr: airportStatusSchema,
  rwys: z.array(runwayNameSchema).max(MAX_RUNWAYS_PER_APT),
  vdp: airportStatusSchema,
  icao: icaoSchema,
});

export const airportsInitSchema = z
  .array(airportInitItemSchema)
  .max(MAX_AIRPORTS_PER_INIT);

export const airportRunwayUpdateSchema = z.object({
  closed: z.boolean(),
  doesTowerOwn: z.boolean(),
  obstructed: z.boolean(),
  crossing: z.boolean().optional(),
  name: runwayNameSchema,
  pending: runwayPendingSchema.optional(),
  pendingCallsign: controllerCallsignSchema.optional(),
});

export const airportsUpdateSchema = z.object({
  adr: airportStatusSchema.optional(),
  rwys: z.array(airportRunwayUpdateSchema).max(MAX_RUNWAYS_PER_APT).optional(),
  vdp: airportStatusSchema.optional(),
  icao: icaoSchema,
  activeCommConfigId: groundOverlayConfigIdSchema.optional(),
  activeLowVisConfigId: groundOverlayConfigIdSchema.optional(),
});

export const airportSnapshotSchema = z.object({
  icao: z.string(),
  adr: airportStatusSchema,
  vdp: airportStatusSchema,
  rwys: z.array(
    z.object({
      name: z.string(),
      doesTowerOwn: z.boolean(),
      closed: z.boolean(),
      obstructed: z.boolean(),
      crossing: z.boolean().optional(),
      pending: runwayPendingSchema.optional(),
      pendingCallsign: z.string().optional(),
    })
  ),
  activeCommConfigId: z.string().nullable().optional(),
  activeLowVisConfigId: z.string().nullable().optional(),
});

export const airportsSnapshotListSchema = z.array(airportSnapshotSchema);

export const flightplanScratchpadSchema = z.object({
  callsign: callsignSchema,
  sfi: sfiSchema,
});

export const flightplanRouteSchema = z.object({
  callsign: callsignSchema,
  runway: arrivalRunwaySchema,
});

const bayUiSchema = z.object({
  override: z.enum(["dep", "over", "arr", "cct"]).nullable().optional(),
  cock: z.boolean().optional(),
  hat: z.boolean().optional(),
  border: z.boolean().optional(),
  selectedArrivalAirport: z.string().max(4).optional(),
});

const vehicleSchema = z.object({
  from: printable120,
  to: printable120,
  twy: printable120,
  rwys: z.array(z.string().max(8)).max(16),
  clx: printable120,
});

const accOverlaySchema = z.object({
  instructions: printable120,
  holdInstructions: printable120,
  efcPrefix: z.enum(["EFC", "EAC", "PIAT", ""]),
  efc: z.string().max(32).regex(PRINTABLE_ASCII),
  approach: printable120,
});

export const stripOverlaySchema = z.object({
  callsign: callsignSchema,
  at: z.number().int().nonnegative(),
  bay: bayNameSchema.nullable().optional(),
  isCocked: z.boolean().optional(),
  keep: z.boolean().optional(),
  onFreq: z.enum(["on", "x", ""]).optional(),
  release: z.enum(["req", "ok", ""]).optional(),
  pdcPending: z.boolean().optional(),
  pdcCancelled: z.boolean().optional(),
  deiceStage: z.enum(["", "on", "fin"]).optional(),
  hsrun: z.boolean().optional(),
  svfr: z.boolean().optional(),
  cnlIfr: z.boolean().optional(),
  twrCtrl: z.boolean().optional(),
  medevac: z.boolean().optional(),
  link: z.string().max(32).regex(PRINTABLE_ASCII).optional(),
  pilotDesc: z.enum(["", "1ST", "SOLO", "INST", "CHK", "PVT"]).optional(),
  clxLimitActive: z.boolean().optional(),
  clxLimitPendingDep: z.boolean().optional(),
  clxLimitPendingArr: z.boolean().optional(),
  hdgAltPending: z.boolean().optional(),
  stripLevel: z.enum(["L1", "L2", "L3"]).nullable().optional(),
  stripPeekL3: z.boolean().optional(),
  siteRemarks: printable120.optional(),
  mvt: z.string().max(8).optional(),
  activity: z
    .enum(["T/G", "S/G", "L/A", "F/S", "OPT", "SOVR", "DEP", ""])
    .optional(),
  evt: hhmmSchema.optional(),
  count: z.number().int().nonnegative().max(999).optional(),
  rodsAckedDep: z.boolean().optional(),
  rodsAckedArr: z.boolean().optional(),
  bayUi: bayUiSchema.optional(),
  isVehicle: z.boolean().optional(),
  vehicle: vehicleSchema.nullable().optional(),
  deleted: z.boolean().optional(),
  reqFlowTime: z.string().max(8).optional(),
  approvedFlowTime: z.string().max(8).optional(),
  workingFlowTime: z.string().max(8).optional(),
  flowReconcile: z.boolean().optional(),
  lastAckProgramType: printable120.optional(),
  lastAckEdct: z.string().max(8).optional(),
  acc: accOverlaySchema.optional(),
  altBlockCleared: shortField.optional(),
  altReported: shortField.optional(),
  depAux: shortField.optional(),
  arrAux: shortField.optional(),
  nadp1: z.boolean().optional(),
  visualDeparture: z.boolean().optional(),
  deice: z.boolean().optional(),
  runup: z.boolean().optional(),
  intercept: z.boolean().optional(),
  contactDeparture: z.boolean().optional(),
  depParking: shortField.optional(),
  arrParking: shortField.optional(),
  depClx: shortField.optional(),
  arrClx: shortField.optional(),
  intx: shortField.optional(),
  depNotepad: printable120.optional(),
  arrNotepad: printable120.optional(),
  mach: z.string().max(8).regex(PRINTABLE_ASCII).optional(),
  speedAdornment: z.string().max(4).regex(PRINTABLE_ASCII).optional(),
});

export type StripOverlay = z.infer<typeof stripOverlaySchema>;

const stripOrderSchema = z.object({
  seqArr: z.array(callsignSchema).max(MAX_ORDER_CALLSIGNS).optional(),
  seqDep: z.array(callsignSchema).max(MAX_ORDER_CALLSIGNS).optional(),
});

export const stripsUpdateSchema = z.object({
  icao: icaoSchema,
  strips: z.record(z.string(), stripOverlaySchema.nullable()).optional(),
  order: stripOrderSchema.optional(),
  replace: z.boolean().optional(),
});

export const stripSnapshotSchema = z.object({
  icao: z.string(),
  strips: z.record(z.string(), stripOverlaySchema).default({}),
  order: z
    .object({
      seqArr: z.array(z.string()).optional().default([]),
      seqDep: z.array(z.string()).optional().default([]),
    })
    .optional()
    .default({ seqArr: [], seqDep: [] }),
});

export const stripsSnapshotListSchema = z.array(stripSnapshotSchema);

const noteIdSchema = z.string().min(1).max(64);
const infoPrintable = z.string().max(500).regex(PRINTABLE_ASCII);

export const airportNoteSchema = z.object({
  id: noteIdSchema,
  kind: z.enum([
    "INFO",
    "ICING",
    "TURB",
    "BRAKING",
    "SNAG",
    "DIVIDER",
    "RPAS",
  ]),
  text: infoPrintable,
  validFrom: z.string().max(16).optional(),
  validTo: z.string().max(16).optional(),
  act: z.string().max(32).optional(),
  rwy: z.string().max(16).optional(),
  tm: z.string().max(16).optional(),
  rep: z.string().max(32).optional(),
  rmk: infoPrintable.optional(),
  cs: z.string().max(12).optional(),
  ack: z.boolean().optional(),
  hid: z.number().int().nonnegative().optional(),
  createdAt: z.number().int().nonnegative(),
});

export type AirportNoteState = z.infer<typeof airportNoteSchema>;

export const infoUpdateSchema = z.object({
  icao: icaoSchema,
  notes: z.array(airportNoteSchema).max(MAX_NOTES_PER_AIRPORT).optional(),
  upsert: airportNoteSchema.optional(),
  removeIds: z.array(noteIdSchema).max(MAX_NOTES_PER_AIRPORT).optional(),
  replace: z.boolean().optional(),
});

export const infoSnapshotSchema = z.object({
  icao: z.string(),
  notes: z.array(airportNoteSchema).default([]),
});

export const infoSnapshotListSchema = z.array(infoSnapshotSchema);

export const flowProgramSchema = z.object({
  id: z.string().min(1).max(32),
  apt: icaoSchema,
  type: z.enum(["GDP", "APREQ", "GDP/A", "G/S", "GS C1", "GS C2"]),
  acft: z.enum(["ALL", "JET", "PROP"]),
  start: hhmmSchema,
  end: hhmmSchema,
  rate: z.number().int().min(0).max(999).optional(),
});

export type FlowProgramState = z.infer<typeof flowProgramSchema>;

export const flowUpdateSchema = z.object({
  programs: z.array(flowProgramSchema).max(MAX_FLOW_PROGRAMS).optional(),
  upsert: flowProgramSchema.optional(),
  removeIds: z
    .array(z.string().min(1).max(32))
    .max(MAX_FLOW_PROGRAMS)
    .optional(),
  replace: z.boolean().optional(),
});

export const flowSnapshotSchema = z.object({
  programs: z.array(flowProgramSchema).default([]),
});

const tmuHistoryEntrySchema = z.object({
  t: z.string().regex(/^\d{4}$/),
  cs: callsignSchema.optional(),
  apt: icaoSchema.optional(),
  what: z
    .string()
    .min(1)
    .max(120)
    .regex(/^[\x20-\x7E]+$/),
  by: controllerCallsignSchema.optional(),
});

export type TmuHistoryEntry = z.infer<typeof tmuHistoryEntrySchema>;

const rateRowSchema = z.tuple([
  z.number().int().min(0).max(999),
  z.number().int().min(0).max(999),
  z.number().int().min(0).max(999),
]);

export const tmuUpdateSchema = z.object({
  aarPlan: z.record(hhSchema, z.number().int().min(0).max(999)).optional(),
  aarOverride: z.number().int().min(0).max(999).nullable().optional(),
  rates: z.record(z.string().min(1).max(24), rateRowSchema).optional(),
  notes: z
    .record(icaoSchema, z.string().max(160).regex(PRINTABLE_ASCII))
    .optional(),
  history: z.array(tmuHistoryEntrySchema).max(MAX_TMU_HISTORY).optional(),
  appendHistory: tmuHistoryEntrySchema.optional(),
  clearHistory: z.boolean().optional(),
  replace: z.boolean().optional(),
});

export const tmuSnapshotSchema = z.object({
  aarPlan: z.record(z.string(), z.number()).optional(),
  aarOverride: z.number().nullable().optional(),
  rates: z
    .record(z.string(), z.tuple([z.number(), z.number(), z.number()]))
    .optional(),
  notes: z.record(z.string(), z.string()).optional(),
  history: z
    .array(
      z.object({
        t: z.string(),
        cs: z.string().optional(),
        apt: z.string().optional(),
        what: z.string(),
        by: z.string().optional(),
      })
    )
    .optional(),
});

export type TmuState = {
  aarPlan: Record<string, number>;
  aarOverride?: number;
  rates: Record<string, [number, number, number]>;
  notes: Record<string, string>;
  history: TmuHistoryEntry[];
};

const spacerPendingSchema = z.object({
  callsign: callsignSchema,
  preferredTime: hhmmSchema,
  proposedTime: hhmmSchema,
  outOfWindow: z.boolean(),
  createdAt: z.number().int().nonnegative(),
});

const spacerAssignedSchema = z.object({
  callsign: callsignSchema,
  flowTime: hhmmSchema,
  status: z.enum(["approved", "denied"]),
});

export const sassSpacerUpdateSchema = z.object({
  airport: icaoSchema,
  active: z.boolean().optional(),
  intervalMinutes: z.number().int().min(1).max(60).optional(),
  masterCallsign: controllerCallsignSchema.optional(),
  pending: z.array(spacerPendingSchema).max(MAX_PENDING).optional(),
  assigned: z.array(spacerAssignedSchema).max(MAX_ASSIGNED).optional(),
  removePendingCallsigns: z.array(callsignSchema).max(MAX_PENDING).optional(),
  removeAssignedCallsigns: z.array(callsignSchema).max(MAX_ASSIGNED).optional(),
  replaceLists: z.boolean().optional(),
});

export const sassSpacerSnapshotSchema = z.object({
  airport: z.string(),
  active: z.boolean(),
  intervalMinutes: z.number(),
  masterCallsign: z.string(),
  pending: z
    .array(
      z.object({
        callsign: z.string(),
        preferredTime: z.string(),
        proposedTime: z.string(),
        outOfWindow: z.boolean(),
        createdAt: z.number(),
      })
    )
    .optional()
    .default([]),
  assigned: z
    .array(
      z.object({
        callsign: z.string(),
        flowTime: z.string(),
        status: z.enum(["approved", "denied"]),
      })
    )
    .optional()
    .default([]),
});

export const sassSpacerSnapshotListSchema = z.array(sassSpacerSnapshotSchema);

export type SassSpacerState = z.infer<typeof sassSpacerSnapshotSchema>;

export const presenceUpdateSchema = z.object({
  cid: cidSchema,
  callsign: controllerCallsignSchema,
  position: z
    .string()
    .max(32)
    .regex(/^[A-Za-z0-9_/-]*$/)
    .optional()
    .default(""),
  canEdit: z.boolean().optional().default(true),
});

export const presenceSnapshotSchema = z.object({
  users: z
    .array(
      z.object({
        cid: z.string(),
        callsign: z.string(),
        position: z.string(),
        canEdit: z.boolean(),
        at: z.number().optional(),
      })
    )
    .default([]),
  me: z
    .object({
      canEdit: z.boolean(),
      reason: z.string(),
      callsign: z.string(),
      cid: z.string(),
    })
    .optional(),
});

const cjsTokenSchema = z
  .string()
  .min(1)
  .max(32)
  .regex(/^[A-Za-z0-9_/-]+$/)
  .transform((s) => s.toUpperCase());

export const voiceControllerListSchema = z.object({
  cjs: z.array(cjsTokenSchema).max(MAX_CONTROLLER_CJS),
});

export const voiceTxSchema = z.object({
  toCid: cidSchema,
  sessionId: z.string().min(1).max(80).optional(),
});

export const voiceSignalSchema = z.object({
  toCid: cidSchema,
  sessionId: z.string().min(1).max(80),
  type: z.enum(["offer", "answer", "ice", "hangup"]),
  sdp: z.string().max(12_000).optional(),
  candidate: z.unknown().optional(),
});

export const voiceRxSchema = z
  .object({
    fromCid: z.string(),
    fromCjs: z.string().optional(),
    sessionId: z.string().optional(),
  })
  .passthrough();

export const voiceTxRejectedSchema = z
  .object({
    toCid: z.string(),
    reason: z.string().optional(),
  })
  .passthrough();

export const voiceInboundSignalSchema = z
  .object({
    fromCid: z.string(),
    toCid: z.string().optional(),
    sessionId: z.string(),
    type: z.enum(["offer", "answer", "ice", "hangup"]),
    sdp: z.string().optional(),
    candidate: z.unknown().optional(),
  })
  .passthrough();

const sectorNameSchema = z
  .string()
  .min(1)
  .max(64)
  .regex(/^[A-Za-z0-9._\- ]+$/);

export const awfUpdateSchema = z.object({
  name: sectorNameSchema,
  active: z.boolean().optional(),
  ownerCallsign: controllerCallsignSchema.optional(),
  givenByCallsign: controllerCallsignSchema.optional(),
});

export const awfSnapshotSchema = z.object({
  name: z.string(),
  active: z.boolean(),
  ownerCallsign: z.string(),
  givenByCallsign: z.string(),
});

export const awfSnapshotListSchema = z.array(awfSnapshotSchema);

export type AwfSectorRoomState = z.infer<typeof awfSnapshotSchema>;

export const syncErrorSchema = z.object({
  event: z.string(),
  code: z.enum(SYNC_ERROR_CODES),
  message: z.string(),
  at: z.number(),
});

export const authCidSchema = z.object({
  verified: z.boolean(),
  cid: z.string().nullable().optional(),
  profileType: z.enum(["center", "terminal", "tower"]).nullable().optional(),
  callsign: z.string().nullable().optional(),
  reason: z.string().optional(),
});

export const authProfileSchema = z.object({
  cid: z.string().nullable().optional(),
  sessionCid: z.string().nullable().optional(),
  profileType: z.enum(["center", "terminal", "tower"]).nullable().optional(),
  localCallsign: z.string().nullable().optional(),
});
