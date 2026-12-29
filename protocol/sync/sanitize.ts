import * as z from "zod";

/** Visible ASCII only (no control chars, no Unicode) for strip/route text. */
export const PRINTABLE_ASCII = /^[\x20-\x7E]*$/;

export const MAX_AIRPORTS_INIT_BYTES = 512_000;
export const MAX_AIRPORTS_UPDATE_BYTES = 32_000;
export const MAX_FLIGHTPLAN_BYTES = 4_096;
export const MAX_AIRPORTS_PER_INIT = 200;
export const MAX_RUNWAYS_PER_APT = 32;

export const callsignSchema = z
  .string()
  .min(1)
  .max(12)
  .regex(/^[A-Za-z0-9]+$/)
  .transform((s) => s.toUpperCase());

export const icaoSchema = z
  .string()
  .length(4)
  .regex(/^[A-Za-z]{4}$/)
  .transform((s) => s.toUpperCase());

export const scratchpadSchema = z.string().max(10).regex(PRINTABLE_ASCII);

export const routeSchema = z.string().max(500).regex(PRINTABLE_ASCII);

/** Arrival runway designator relayed between VAATS controllers (`24`, `24L`). */
export const arrivalRunwaySchema = z
  .string()
  .trim()
  .transform((s) => s.toUpperCase())
  .pipe(z.string().regex(/^[0-3][0-9][LCR]?$/));

/** Single-character arrival SFI relayed between VAATS controllers. */
export const sfiSchema = z
  .string()
  .trim()
  .transform((s) => s.toUpperCase())
  .pipe(z.string().regex(/^[A-Z0-9]$/));

export const runwayNameSchema = z
  .string()
  .min(1)
  .max(8)
  .regex(/^[A-Za-z0-9/-]+$/);

export const cjsSchema = z.string().max(8).regex(PRINTABLE_ASCII).optional();

/** Controller callsign (may include underscores), empty allowed to clear. */
export const controllerCallsignSchema = z
  .string()
  .max(12)
  .regex(/^[A-Za-z0-9_]*$/)
  .transform((s) => s.toUpperCase());

export const runwayPendingSchema = z.enum(["none", "give", "request"]);

/** Ground layout overlay config ids (UUID or `gf-…`); null clears / Off. */
export const groundOverlayConfigIdSchema = z
  .string()
  .min(1)
  .max(64)
  .regex(/^[A-Za-z0-9_-]+$/)
  .nullable();

export const cidSchema = z
  .string()
  .min(1)
  .max(12)
  .regex(/^[0-9]+$/);

/** Reject non-string or oversized wire payloads before JSON.parse. */
export const parseStringPayload = (
  data: unknown,
  maxBytes: number,
  label: string
): string | null => {
  if (typeof data !== "string") {
    console.error(`VAATS ${label}: expected string payload`);
    return null;
  }

  if (data.length > maxBytes) {
    console.error(`VAATS ${label}: payload exceeds ${maxBytes} bytes`);
    return null;
  }

  return data;
};
