#include "sio_client.h"

#include <afxsock.h>
#include <iostream>
#include <map>
#include <string>
#include "stdio.h"
#include "MessageHandler.h"
#include "CEXCDSBridge.h"
#include "InfParser.h"
#include "KeyboardBridge.h"
#include "PluginLog.h"
#include "PluginSentry.h"
#include "../protocol/BridgeProtocol.h"

#define PLUGIN_NAME		"EXCDS Bridge"
#define PLUGIN_VERSION	BridgeProtocol::PLUGIN_VERSION
#define PLUGIN_AUTHOR	"Kolby Dunning / Liam Shaw"
#define PLUGIN_LICENSE	"Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)"

const std::string BRIDGE_HOST = std::string("http://") + BridgeProtocol::HOST;
const std::string BRIDGE_PORT = std::to_string(BridgeProtocol::PORT);
/** STATUS / controllers / RT prune / slim FP heartbeat */
constexpr int BRIDGE_HEARTBEAT_SECONDS = 5;
/** Full FP payload with route points */
constexpr int BRIDGE_FP_FULL_SWEEP_SECONDS = 30;
constexpr size_t MAX_INBOUND_QUEUE = 256;
constexpr UINT WM_EXCDS_DRAIN = WM_APP + 41;
constexpr wchar_t MARSHAL_CLASS[] = L"EXCDSBridgeMarshal";
// The socket connection between the EXCDS program and EuroScope
sio::client socketClient;

// The instance of the bridge, for accessing EuroScope functions from other classes
CEXCDSBridge* instance;

CEXCDSBridge::CEXCDSBridge() :
	EuroScopePlugIn::CPlugIn(
		EuroScopePlugIn::COMPATIBILITY_CODE,
		PLUGIN_NAME,
		PLUGIN_VERSION,
		PLUGIN_AUTHOR,
		PLUGIN_LICENSE
	)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	// Set instance
	instance = this;

	socketClient.set_reconnect_attempts(-1);
	socketClient.set_reconnect_delay(2000);
	socketClient.set_reconnect_delay_max(15000);

	socketClient.set_open_listener([this]() {
		AFX_MANAGE_STATE(AfxGetStaticModuleState());
		bind_events();
		EmitSafe("CONNECTED", sio::string_message::create("true"));
	});

	socketClient.set_close_listener([this](sio::client::close_reason const&) {
		AFX_MANAGE_STATE(AfxGetStaticModuleState());
		_eventsBound = false;
	});

	create_marshal_window();
	ensure_socket_connected();
}

void CEXCDSBridge::ensure_socket_connected()
{
	if (_shutdown || socketClient.opened()) {
		return;
	}

	const std::string token = PluginLog::ReadHandshakeToken();
	if (token.empty()) {
		PluginLog::Write("handshake token missing; waiting for VAATS");
		return;
	}

	try {
		sio::message::ptr auth = sio::object_message::create();
		auth->get_map()["token"] = sio::string_message::create(token);
		auth->get_map()["protocolVersion"] = sio::string_message::create(BridgeProtocol::PROTOCOL_VERSION);
		socketClient.connect(
			BRIDGE_HOST + ":" + BRIDGE_PORT,
			std::map<std::string, std::string>{},
			auth
		);
	}
	catch (...) {
		PluginLog::Write("failed to connect to VAATS");
	}
}

CEXCDSBridge::~CEXCDSBridge()
{
	Shutdown();
}

void CEXCDSBridge::Shutdown()
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	if (_shutdown) {
		return;
	}
	_shutdown = true;

	{
		std::lock_guard<std::mutex> lock(_inboundMutex);
		while (!_inboundQueue.empty()) {
			_inboundQueue.pop();
		}
	}

	sio::socket::ptr sock = socketClient.socket();
	if (sock) {
		try {
			sock->emit("CONNECTED", sio::message::list("false"));
			sock->off_all();
		}
		catch (...) {
		}
	}
	_eventsBound = false;
	try {
		socketClient.sync_close();
	}
	catch (...) {
		socketClient.close();
	}
	destroy_marshal_window();
	clear_session_identity();
	if (instance == this) {
		instance = nullptr;
	}
	PluginLog::Write("plugin shutdown complete");
}

void CEXCDSBridge::bind_queued(sio::socket::ptr sock, const char* name, MessageHandlerFn handler)
{
	sock->on(name, [this, handler](sio::event& e) {
		queue_inbound_command(e, handler);
	});
}

void CEXCDSBridge::reject_inbound(sio::event& e, const std::string& reason)
{
	PluginLog::Write(reason);
	try {
		auto response = sio::object_message::create();
		response->get_map()["modified"] = sio::bool_message::create(false);
		response->get_map()["reason"] = sio::string_message::create(reason);
		e.put_ack_message(response);
	}
	catch (...) {
	}
}

void CEXCDSBridge::queue_inbound_command(sio::event& e, MessageHandlerFn handler)
{
	e.defer_ack();
	auto owned = std::make_shared<sio::event>(e);

	{
		std::lock_guard<std::mutex> lock(_inboundMutex);
		if (_inboundQueue.size() >= MAX_INBOUND_QUEUE) {
			reject_inbound(*owned, "inbound command queue full");
			sio::socket::ptr sock = IsSocketOpen() ? GetSocket() : sio::socket::ptr();
			if (sock) {
				try {
					sock->complete_ack(*owned);
				}
				catch (...) {
				}
			}
			return;
		}
		_inboundQueue.push(PendingInboundCommand{ std::move(owned), handler });
	}

	if (_marshalHwnd) {
		PostMessage(_marshalHwnd, WM_EXCDS_DRAIN, 0, 0);
	}
}

void CEXCDSBridge::drain_inbound_commands()
{
	std::queue<PendingInboundCommand> batch;
	{
		std::lock_guard<std::mutex> lock(_inboundMutex);
		batch.swap(_inboundQueue);
	}

	sio::socket::ptr sock = IsSocketOpen() ? GetSocket() : sio::socket::ptr();

	while (!batch.empty()) {
		PendingInboundCommand cmd = std::move(batch.front());
		batch.pop();

		try {
			if (cmd.event && cmd.handler) {
				sio::message::ptr payload = cmd.event->get_message();
				if (!payload || payload->get_flag() != sio::message::flag_object) {
					reject_inbound(*cmd.event, "command payload must be an object");
				}
				else {
					(_messageHandler.*(cmd.handler))(*cmd.event);
				}
			}
		}
		catch (...) {
			PluginLog::Write("queued handler exception");
			PluginSentry::CaptureMessage("queued handler exception");
			if (cmd.event) {
				reject_inbound(*cmd.event, "queued handler exception");
			}
		}

		if (sock && cmd.event) {
			try {
				sock->complete_ack(*cmd.event);
			}
			catch (...) {
				OutputDebugString("EXCDS Bridge: deferred ack failed\n");
			}
		}
	}
}

void CEXCDSBridge::bind_events()
{
	sio::socket::ptr sock = socketClient.socket();
	if (!sock) {
		return;
	}

	// Re-bind after reconnect; off_all clears handlers from any prior socket instance.
	sock->off_all();
	_eventsBound = false;

	// Mutators that touch EuroScope APIs — marshalled onto the plugin/OnTimer thread.
	bind_queued(sock, BridgeProtocol::UPDATE_ALTITUDE, &MessageHandler::UpdateAltitude);
	bind_queued(sock, BridgeProtocol::UPDATE_SCRATCHPAD, &MessageHandler::UpdateScratchPad);
	bind_queued(sock, BridgeProtocol::UPDATE_TIME, &MessageHandler::UpdateTime);
	bind_queued(sock, BridgeProtocol::UPDATE_DEPARTURE_TIME, &MessageHandler::UpdateDepartureTime);
	bind_queued(sock, BridgeProtocol::UPDATE_SPEED, &MessageHandler::UpdateSpeed);
	bind_queued(sock, BridgeProtocol::UPDATE_STATUS, &MessageHandler::UpdateAircraftStatus);
	bind_queued(sock, BridgeProtocol::UPDATE_DIRECT, &MessageHandler::UpdateDirectTo);
	bind_queued(sock, BridgeProtocol::UPDATE_FLIGHT_PLAN, &MessageHandler::UpdateFlightPlan);
	bind_queued(sock, BridgeProtocol::UPDATE_ROUTE, &MessageHandler::UpdateRoute);
	bind_queued(sock, BridgeProtocol::UPDATE_SQUAWK, &MessageHandler::UpdateSquawk);
	bind_queued(sock, BridgeProtocol::NEW_FLIGHT_PLAN, &MessageHandler::HandleNewFlightPlan);
	bind_queued(sock, BridgeProtocol::UPDATE_POSITIONS, &MessageHandler::UpdatePositions);
	bind_queued(sock, BridgeProtocol::REFUSE_COORD, &MessageHandler::RefuseCoordination);
	bind_queued(sock, BridgeProtocol::ACCEPT_COORD, &MessageHandler::AcceptCoordination);
	bind_queued(sock, BridgeProtocol::CORRELATE_TARGET, &MessageHandler::CorrelateTarget);
	bind_queued(sock, BridgeProtocol::DECORRELATE_TARGET, &MessageHandler::DecorrelateTarget);
	bind_queued(sock, BridgeProtocol::UPDATE_ANNOTATION, &MessageHandler::UpdateAnnotation);
	bind_queued(sock, BridgeProtocol::UPDATE_AIRCRAFT_STATE, &MessageHandler::UpdateAircraftState);
	bind_queued(sock, BridgeProtocol::PUSH_FLIGHT_STRIP, &MessageHandler::PushFlightStrip);
	bind_queued(sock, BridgeProtocol::UPDATE_COMM_TYPE, &MessageHandler::UpdateCommuncationType);
	bind_queued(sock, BridgeProtocol::SYNC_ANNOTATIONS, &MessageHandler::SyncAnnotations);
	bind_queued(sock, BridgeProtocol::INITIATE_COORDINATION, &MessageHandler::InitiateCoordination);
	bind_queued(sock, BridgeProtocol::REQUEST_ALL_FP_DATA, &MessageHandler::RequestAllAircraft);
	bind_queued(sock, BridgeProtocol::REQUEST_FP_DATA_CALLSIGN, &MessageHandler::RequestAircraftByCallsign);
	bind_queued(sock, BridgeProtocol::REQUEST_FP_DATA_DESTINATION, &MessageHandler::RequestAircraftByDestination);

	bind_queued(sock, BridgeProtocol::UPDATE_TRACKING_STATUS, &MessageHandler::UpdateTrackingStatus);
	bind_queued(sock, BridgeProtocol::HANDOFF_TARGET, &MessageHandler::HandoffTarget);
	bind_queued(sock, BridgeProtocol::REFUSE_HANDOFF, &MessageHandler::RefuseHandoff);
	bind_queued(sock, BridgeProtocol::ACCEPT_HANDOFF, &MessageHandler::AcceptHandoff);
	bind_queued(sock, BridgeProtocol::SEND_PDC, &MessageHandler::SendPDC);
	bind_queued(sock, BridgeProtocol::SEND_RAW_MESSAGE, &MessageHandler::SendRawTextMessage);
	bind_queued(sock, BridgeProtocol::SEND_FREQ_MESSAGE, &MessageHandler::SendFrequencyMessage);

	_eventsBound = true;
}

void CEXCDSBridge::emit_heartbeat(bool fullFlightPlans)
{
	CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();
	if (!bridgeInstance || !IsSocketOpen()) {
		return;
	}

	sio::message::ptr controllerMessage = sio::array_message::create();
	EuroScopePlugIn::CController controller = bridgeInstance->ControllerSelectFirst();

	while (controller.IsValid())
	{
		if (controller.GetRating() < 11 && (!controller.IsController())) {
			controller = bridgeInstance->ControllerSelectNext(controller);
			continue;
		}

		std::string controllerId = controller.GetPositionId();
		std::string controllerCallsign = controller.GetCallsign();
		double controllerFrequency = controller.GetPrimaryFrequency();
		int facility = controller.GetFacility();

		sio::message::ptr msg = sio::object_message::create();

		msg->get_map()["callsign"] = sio::string_message::create(controllerCallsign);
		msg->get_map()["cjs"] = sio::string_message::create(controllerId);
		msg->get_map()["frequency"] = sio::double_message::create(controllerFrequency);
		msg->get_map()["facility"] = sio::int_message::create(facility);
		msg->get_map()["rating"] = sio::int_message::create(controller.GetRating());
		msg->get_map()["relevant"] = sio::bool_message::create(controller.GetPositionIdentified());
		msg->get_map()["isBreaking"] = sio::bool_message::create(controller.IsBreaking());
		msg->get_map()["isEuroscope"] = sio::bool_message::create(controller.IsOngoingAble());

		controllerMessage->get_vector().push_back(msg);

		controller = bridgeInstance->ControllerSelectNext(controller);
	}

	EmitSafe("SEND_CTRLR_DATA", controllerMessage);

	sio::message::ptr statusMessage = sio::object_message::create();

	EuroScopePlugIn::CController me = bridgeInstance->ControllerMyself();
	if (me.IsValid()) {
		statusMessage->get_map()["cjs"] = sio::string_message::create(me.GetPositionId());
		statusMessage->get_map()["callsign"] = sio::string_message::create(me.GetCallsign());
		statusMessage->get_map()["frequency"] = sio::double_message::create(me.GetPrimaryFrequency());
		statusMessage->get_map()["facility"] = sio::int_message::create(me.GetFacility());
		statusMessage->get_map()["sector_file"] = sio::string_message::create(me.GetSectorFileName());
		statusMessage->get_map()["break"] = sio::bool_message::create(me.IsBreaking());
	}

	statusMessage->get_map()["plugin_version"] = sio::string_message::create(PLUGIN_VERSION);
	statusMessage->get_map()["connection"] = sio::int_message::create(bridgeInstance->GetConnectionType());
	if (!bridgeInstance->_sessionCid.empty()) {
		statusMessage->get_map()["cid"] = sio::string_message::create(bridgeInstance->_sessionCid);
	}
	if (!bridgeInstance->_euroscopeVersion.empty()) {
		statusMessage->get_map()["euroscope_version"] = sio::string_message::create(bridgeInstance->_euroscopeVersion);
	}
	if (!bridgeInstance->_sessionPlugins.empty()) {
		sio::message::ptr plugins = sio::array_message::create();
		for (const InfPlugin& plugin : bridgeInstance->_sessionPlugins) {
			sio::message::ptr entry = sio::object_message::create();
			entry->get_map()["name"] = sio::string_message::create(plugin.name);
			entry->get_map()["version"] = sio::string_message::create(plugin.version);
			plugins->get_vector().push_back(entry);
		}
		statusMessage->get_map()["plugins"] = plugins;
	}

	EmitSafe("STATUS", statusMessage);

	EuroScopePlugIn::CFlightPlan flightPlan = bridgeInstance->FlightPlanSelectFirst();

	const bool sendAll = MessageHandler::SendsAllFlightPlans();
	sio::message::ptr arrayMessage = sio::array_message::create();

	while (flightPlan.IsValid()) {
		if (flightPlan.GetState() == 0 && !sendAll) {
			flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
			continue;
		}

		sio::message::ptr msg = sio::object_message::create();
		if (!MessageHandler::PrepareFlightPlanDataResponse(flightPlan, msg, fullFlightPlans)) {
			flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
			continue;
		}
		MessageHandler::AppendFlightPlanEsTracking(flightPlan, msg);

		arrayMessage->get_vector().push_back(msg);

		flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
	}

	EmitSafe("MASS_SEND_FP_DATA", arrayMessage);

	sio::message::ptr validRts = sio::array_message::create();
	EuroScopePlugIn::CRadarTarget rt = bridgeInstance->RadarTargetSelectFirst();

	while (rt.IsValid()) {
		sio::message::ptr id = sio::string_message::create(rt.GetSystemID());
		validRts->get_vector().push_back(id);

		rt = bridgeInstance->RadarTargetSelectNext(rt);
	}

	EmitSafe("MASS_SEND_RT_DATA", validRts);
}

LRESULT CALLBACK CEXCDSBridge::MarshalWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (msg == WM_EXCDS_DRAIN) {
		CEXCDSBridge* bridge = reinterpret_cast<CEXCDSBridge*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
		if (bridge) {
			bridge->drain_inbound_commands();
		}
		return 0;
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

void CEXCDSBridge::create_marshal_window()
{
	WNDCLASSW wc{};
	wc.lpfnWndProc = MarshalWndProc;
	wc.hInstance = AfxGetInstanceHandle();
	wc.lpszClassName = MARSHAL_CLASS;
	RegisterClassW(&wc);

	_marshalHwnd = CreateWindowExW(
		0,
		MARSHAL_CLASS,
		L"",
		0,
		0,
		0,
		0,
		0,
		HWND_MESSAGE,
		nullptr,
		wc.hInstance,
		nullptr
	);
	if (_marshalHwnd) {
		SetWindowLongPtr(_marshalHwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
	}
	else {
		PluginLog::Write("failed to create marshal window");
		PluginSentry::CaptureMessage("failed to create marshal window");
	}
}

void CEXCDSBridge::destroy_marshal_window()
{
	if (_marshalHwnd) {
		DestroyWindow(_marshalHwnd);
		_marshalHwnd = nullptr;
	}
}

void CEXCDSBridge::OnTimer(int counter)
{
	if (_shutdown) {
		return;
	}
	drain_inbound_commands();
	maybe_query_self_inf();

	ensure_socket_connected();
	if (!socketClient.opened()) {
		return;
	}

	if (!_eventsBound) {
		bind_events();
	}

	if (counter % BRIDGE_HEARTBEAT_SECONDS != 0) {
		return;
	}

	const bool fullFlightPlans = (counter % BRIDGE_FP_FULL_SWEEP_SECONDS) == 0;
	emit_heartbeat(fullFlightPlans);
}

void CEXCDSBridge::OnFlightPlanControllerAssignedDataUpdate(EuroScopePlugIn::CFlightPlan fp, int Datatype)
{
	if (fp.GetState() == EuroScopePlugIn::FLIGHT_PLAN_STATE_NON_CONCERNED && !MessageHandler::SendsAllFlightPlans()) return;

	MessageHandler::EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE", Datatype);
}

void CEXCDSBridge::OnFlightPlanFlightPlanDataUpdate(EuroScopePlugIn::CFlightPlan fp)
{
	if (fp.GetState() == EuroScopePlugIn::FLIGHT_PLAN_STATE_NON_CONCERNED && !MessageHandler::SendsAllFlightPlans()) return;

	// Plan-data changes (route/dep/dest/etc.) can change extracted points — include them.
	MessageHandler::EmitFlightPlanPatch(fp, "FP_PLAN_UPDATE", -1, nullptr, nullptr, true);
}

void CEXCDSBridge::OnFlightPlanFlightStripPushed(
	EuroScopePlugIn::CFlightPlan fp,
	const char* sSenderController,
	const char* sTargetController
) {
	MessageHandler::EmitFlightPlanPatch(fp, "FP_STRIP_PUSHED", -1, sSenderController, sTargetController);
}

void CEXCDSBridge::OnPlaneInformationUpdate(const char* sCallsign,
	const char* sLivery,
	const char* sPlaneType)
{
	sio::message::ptr response = sio::object_message::create();

	response->get_map()["callsign"] = sio::string_message::create(sCallsign);
	response->get_map()["type"] = sio::string_message::create(sPlaneType);
	response->get_map()["livery"] = sio::string_message::create(sLivery);

	EmitSafe("SEND_PLANE_DATA", response);
}


void CEXCDSBridge::OnRadarTargetPositionUpdate(EuroScopePlugIn::CRadarTarget rt)
{
	sio::message::ptr response = sio::object_message::create();
	MessageHandler::PrepareRadarTargetPositionResponse(rt, response);
	EmitSafe("SEND_RT_POS_UPDATE_DATA", response);
}

void CEXCDSBridge::OnFlightPlanDisconnect(EuroScopePlugIn::CFlightPlan fp)
{
	sio::message::ptr response = sio::object_message::create();
	response->get_map()["callsign"] = sio::string_message::create(fp.GetCallsign());
	EmitSafe("FP_DISCONNECT", response);
}

void CEXCDSBridge::OnCompileFrequencyChat(const char* sSenderCallsign,
	double Frequency,
	const char* sChatMessage)
{
	sio::message::ptr response = sio::object_message::create();

	response->get_map()["sender"] = sio::string_message::create(sSenderCallsign);
	response->get_map()["channel"] = sio::string_message::create(std::to_string(Frequency));
	response->get_map()["message"] = sio::string_message::create(sChatMessage);
	response->get_map()["type"] = sio::string_message::create("freq");
	EmitSafe("SEND_CHAT_DATA", response);
}

void CEXCDSBridge::OnCompilePrivateChat(const char* sSenderCallsign,
	const char* sReceiverCallsign,
	const char* sChatMessage)
{
	try_capture_self_inf(sSenderCallsign, sReceiverCallsign, sChatMessage);

	sio::message::ptr response = sio::object_message::create();

	response->get_map()["sender"] = sio::string_message::create(sSenderCallsign);
	response->get_map()["channel"] = sio::string_message::create(sReceiverCallsign);
	response->get_map()["message"] = sio::string_message::create(sChatMessage);
	response->get_map()["type"] = sio::string_message::create("pm");
	EmitSafe("SEND_CHAT_DATA", response);
}

void CEXCDSBridge::OnControllerDisconnect(EuroScopePlugIn::CController controller)
{
	sio::message::ptr response = sio::object_message::create();
	response->get_map()["callsign"] = sio::string_message::create(controller.GetCallsign());
	response->get_map()["cjs"] = sio::string_message::create(controller.GetPositionId());
	EmitSafe("CTRLR_DISCONNECT", response);
}

/**
* Helper methods
*/
void CEXCDSBridge::SendEuroscopeMessage(const char* callsign, const char* message, const char* id)
{
	std::string output = std::string(message) + " (ID: " + std::string(id) + ")";

	GetInstance()->DisplayUserMessage(
		"EXCDS Bridge",
		callsign,
		output.c_str(),
		true,
		true,
		false,
		false,
		false
	);
}

void CEXCDSBridge::SendEuroscopeMessage(const char* callsign, ExcdsResponseType type)
{
	ExcdsResponse response(type);

	SendEuroscopeMessage(callsign, response.GetExcdsMessage().c_str(), response.GetCode().c_str());
}

CEXCDSBridge* CEXCDSBridge::GetInstance()
{
	return instance;
}

sio::socket::ptr CEXCDSBridge::GetSocket()
{
	return socketClient.socket();
}

bool CEXCDSBridge::IsSocketOpen()
{
	return socketClient.opened() && socketClient.socket() != nullptr;
}

void CEXCDSBridge::EmitSafe(const std::string& eventName, sio::message::ptr payload)
{
	if (!IsSocketOpen()) {
		return;
	}

	sio::socket::ptr sock = GetSocket();
	if (!sock) {
		return;
	}

	try {
		sock->emit(eventName, payload);
	}
	catch (...) {
		PluginLog::Write("emit failed for " + eventName);
		PluginSentry::CaptureMessage("emit failed for " + eventName);
	}
}

void CEXCDSBridge::clear_session_identity()
{
	_sessionCallsign.clear();
	_sessionCid.clear();
	_euroscopeVersion.clear();
	_sessionPlugins.clear();
	_lastInfQueryAt = 0;
}

void CEXCDSBridge::issue_self_inf(const std::string& callsign)
{
	try {
		std::lock_guard<std::mutex> lock(KeyboardBridge::SendMutex());
		KeyboardBridge::FocusEuroScopeWindow();
		KeyboardBridge::SleepMs(KeyboardBridge::kFocusSettleMs);
		KeyboardBridge::CapsLockGuard capsGuard;
		KeyboardBridge::ReturnToCommandLine();
		const std::string command = ".inf " + callsign;
		KeyboardBridge::SendString(command);
		KeyboardBridge::SendPresses({ KeyboardBridge::kEnter });
		KeyboardBridge::SleepMs(KeyboardBridge::kPostSendMs);
		PluginLog::Write("issued self INF for " + callsign);
	}
	catch (const std::exception& ex) {
		PluginLog::Write(std::string("self INF failed: ") + ex.what());
	}
}

void CEXCDSBridge::maybe_query_self_inf()
{
	const int connection = GetConnectionType();
	if (!InfParser::IsLiveVatsimConnection(connection)) {
		if (!_sessionCid.empty() || !_sessionCallsign.empty()) {
			clear_session_identity();
		}
		return;
	}

	EuroScopePlugIn::CController me = ControllerMyself();
	if (!me.IsValid()) {
		return;
	}

	const char* rawCallsign = me.GetCallsign();
	if (!rawCallsign || !*rawCallsign) {
		return;
	}

	const std::string callsign = rawCallsign;
	if (!_sessionCallsign.empty() && _sessionCallsign != callsign) {
		clear_session_identity();
	}
	_sessionCallsign = callsign;

	if (!_sessionCid.empty()) {
		return;
	}

	const DWORD now = GetTickCount();
	if (_lastInfQueryAt != 0 && (now - _lastInfQueryAt) < 5000) {
		return;
	}
	_lastInfQueryAt = now;
	issue_self_inf(callsign);
}

void CEXCDSBridge::try_capture_self_inf(const char* sender, const char* receiver, const char* message)
{
	if (!sender || !receiver || !message) {
		return;
	}

	const std::string selfCallsign = _sessionCallsign.empty()
		? std::string(ControllerMyself().IsValid() && ControllerMyself().GetCallsign()
			? ControllerMyself().GetCallsign()
			: "")
		: _sessionCallsign;

	if (!InfParser::IsSelfInfReply(sender, receiver, selfCallsign, message)) {
		return;
	}

	const ParsedInf parsed = InfParser::Parse(message);
	if (!parsed.ok) {
		return;
	}

	_sessionCid = parsed.cid;
	_euroscopeVersion = parsed.euroscopeVersion;
	_sessionPlugins = parsed.plugins;
	PluginLog::Write("captured session CID " + _sessionCid);
}
