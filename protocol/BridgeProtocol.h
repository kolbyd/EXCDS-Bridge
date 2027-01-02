#pragma once

// Vendored from iidsv2 shared/protocol. Do not edit by hand.
namespace BridgeProtocol {
	static const char* const PLUGIN_VERSION = "2.5.1";
	static const char* const PROTOCOL_VERSION = "1.0.0";
	static const char* const HOST = "127.0.0.1";
	static const int PORT = 7501;

	static const char* const UPDATE_ALTITUDE = "UPDATE_ALTITUDE";
	static const char* const UPDATE_SCRATCHPAD = "UPDATE_SCRATCHPAD";
	static const char* const UPDATE_STATUS = "UPDATE_STATUS";
	static const char* const UPDATE_TRACKING_STATUS = "UPDATE_TRACKING_STATUS";
	static const char* const UPDATE_SPEED = "UPDATE_SPEED";
	static const char* const UPDATE_TIME = "UPDATE_TIME";
	static const char* const UPDATE_DEPARTURE_TIME = "UPDATE_DEPARTURE_TIME";
	static const char* const UPDATE_DIRECT = "UPDATE_DIRECT";
	static const char* const UPDATE_ROUTE = "UPDATE_ROUTE";
	static const char* const UPDATE_FLIGHT_PLAN = "UPDATE_FLIGHT_PLAN";
	static const char* const UPDATE_SQUAWK = "UPDATE_SQUAWK";
	static const char* const UPDATE_ANNOTATION = "UPDATE_ANNOTATION";
	static const char* const SYNC_ANNOTATIONS = "SYNC_ANNOTATIONS";
	static const char* const UPDATE_AIRCRAFT_STATE = "UPDATE_AIRCRAFT_STATE";
	static const char* const UPDATE_COMM_TYPE = "UPDATE_COMM_TYPE";
	static const char* const NEW_FLIGHT_PLAN = "NEW_FLIGHT_PLAN";
	static const char* const UPDATE_POSITIONS = "UPDATE_POSITIONS";
	static const char* const HANDOFF_TARGET = "HANDOFF_TARGET";
	static const char* const ACCEPT_HANDOFF = "ACCEPT_HANDOFF";
	static const char* const REFUSE_HANDOFF = "REFUSE_HANDOFF";
	static const char* const ACCEPT_COORD = "ACCEPT_COORD";
	static const char* const REFUSE_COORD = "REFUSE_COORD";
	static const char* const INITIATE_COORDINATION = "INITIATE_COORDINATION";
	static const char* const CORRELATE_TARGET = "CORRELATE_TARGET";
	static const char* const DECORRELATE_TARGET = "DECORRELATE_TARGET";
	static const char* const PUSH_FLIGHT_STRIP = "PUSH_FLIGHT_STRIP";
	static const char* const SEND_PDC = "SEND_PDC";
	static const char* const SEND_FREQ_MESSAGE = "SEND_FREQ_MESSAGE";
	static const char* const SEND_RAW_MESSAGE = "SEND_RAW_MESSAGE";
	static const char* const REQUEST_ALL_FP_DATA = "REQUEST_ALL_FP_DATA";
	static const char* const REQUEST_FP_DATA_CALLSIGN = "REQUEST_FP_DATA_CALLSIGN";
	static const char* const REQUEST_FP_DATA_DESTINATION = "REQUEST_FP_DATA_DESTINATION";

	static const char* const CONNECTED = "CONNECTED";
	static const char* const STATUS = "STATUS";
	static const char* const SEND_CTRLR_DATA = "SEND_CTRLR_DATA";
	static const char* const MASS_SEND_FP_DATA = "MASS_SEND_FP_DATA";
	static const char* const SEND_FP_DATA = "SEND_FP_DATA";
	static const char* const MASS_SEND_RT_DATA = "MASS_SEND_RT_DATA";
	static const char* const SEND_RT_DATA = "SEND_RT_DATA";
	static const char* const SEND_RT_POS_UPDATE_DATA = "SEND_RT_POS_UPDATE_DATA";
	static const char* const RT_CORRELATION_UPDATE = "RT_CORRELATION_UPDATE";
	static const char* const FP_PLAN_UPDATE = "FP_PLAN_UPDATE";
	static const char* const FP_CTRL_UPDATE = "FP_CTRL_UPDATE";
	static const char* const FP_STRIP_PUSHED = "FP_STRIP_PUSHED";
	static const char* const FP_DISCONNECT = "FP_DISCONNECT";
	static const char* const SEND_CHAT_DATA = "SEND_CHAT_DATA";
	static const char* const SEND_PLANE_DATA = "SEND_PLANE_DATA";
	static const char* const CTRLR_DISCONNECT = "CTRLR_DISCONNECT";
	static const char* const BRIDGE_COMMAND_REJECTED = "BRIDGE_COMMAND_REJECTED";
};
