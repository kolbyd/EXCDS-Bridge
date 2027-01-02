/** Wire-protocol revision for iidsv2, vaats-server, and EXCDS-Bridge. */
export const PROTOCOL_VERSION = "1.0.0";

/** Handshake auth must carry this exact protocol revision. */
export const isProtocolVersionCompatible = (value: unknown): boolean =>
  value === PROTOCOL_VERSION;

/** Must match PLUGIN_VERSION in EXCDS-Bridge CEXCDSBridge.cpp */
export const EUROSCOPE_BRIDGE_VERSION = "2.5.1";

export const EUROSCOPE_BRIDGE_HOST = "127.0.0.1";
export const EUROSCOPE_BRIDGE_PORT = 7501;
