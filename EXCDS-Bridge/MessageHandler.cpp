#include "sio_client.h"
#include <chrono>
#include <iostream>
#include <string>
#include <sstream>
#include <regex>
#include <stdexcept>
#include <time.h>
#include <vector>
#include <mutex>
#include <algorithm>
#include <cctype>
#include <Windows.h>
#include <unordered_set>
#include "ApiHelper.h"
#include "AircraftInfoParser.h"
#include "EuroScopePlugIn.h"
#include "CEXCDSBridge.h"
#include "KeyboardBridge.h"

#include "MessageHandler.h"
#include "PluginSentry.h"

using namespace sio;

extern sio::client socketClient;

namespace {
	typedef std::tuple<std::string, EuroScopePlugIn::CPosition> EstimatePosn;
	std::vector<EstimatePosn> estimates;

	CEXCDSBridge* GetBridgeInstance() {
		return CEXCDSBridge::GetInstance();
	}
}

#pragma region Update_Methods

void MessageHandler::UpdatePositions(sio::event& e)
{
	try {
		const auto positions = e.get_message()->get_map()["positions"]->get_vector();

		estimates.clear();
		estimates.reserve(positions.size());

		for (const auto& position : positions) {
			const std::string name = position->get_map()["name"]->get_string();
			const std::string lat = position->get_map()["lat"]->get_string();
			const std::string lon = position->get_map()["lon"]->get_string();

			EuroScopePlugIn::CPosition pos;
			pos.LoadFromStrings(lon.c_str(), lat.c_str());
			estimates.emplace_back(name, pos);
		}

		auto response = object_message::create();
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (const std::exception& ex) {
		const std::string errorMsg = "Failed to update positions: " + std::string(ex.what());
		OutputDebugString(errorMsg.c_str());
		PluginSentry::CaptureMessage(errorMsg);
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, errorMsg);
		}
		catch (...) {}
	}
	catch (...) {
		OutputDebugString("Failed to update positions: Unknown error");
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, "Failed to update positions.");
		}
		catch (...) {}
	}
}

void MessageHandler::SendPDC(sio::event& e)
{
	try {
		std::lock_guard<std::mutex> lock(KeyboardBridge::SendMutex());

		const std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		const std::string value = e.get_message()->get_map()["value"]->get_string();

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		KeyboardBridge::FocusEuroScopeWindow();
		KeyboardBridge::SleepMs(KeyboardBridge::kFocusSettleMs);
		KeyboardBridge::CapsLockGuard capsGuard;

		KeyboardBridge::ReturnToCommandLine();

		std::string pdcTarget;
		pdcTarget.reserve(7 + callsign.length());
		pdcTarget = ".chat " + callsign;

		KeyboardBridge::SendString(pdcTarget);
		KeyboardBridge::SendPresses({ KeyboardBridge::kEnter });
		KeyboardBridge::SleepMs(KeyboardBridge::kOpenChatMs);

		KeyboardBridge::SendString(value);
		KeyboardBridge::SendPresses({ KeyboardBridge::kEnter });
		KeyboardBridge::SleepMs(KeyboardBridge::kPostSendMs);

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (const std::exception& ex) {
		const std::string errorMsg = "PDC Error: " + std::string(ex.what());
		CEXCDSBridge::SendEuroscopeMessage("PDC WARNING", errorMsg.c_str(), "UNKNOWN");
		OutputDebugString(errorMsg.c_str());
		PluginSentry::CaptureMessage(errorMsg);
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, errorMsg);
		}
		catch (...) {}
	}
}

void MessageHandler::SendFrequencyMessage(sio::event& e)
{
	try {
		std::lock_guard<std::mutex> lock(KeyboardBridge::SendMutex());

		const std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		const std::string value = e.get_message()->get_map()["value"]->get_string();

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		KeyboardBridge::FocusEuroScopeWindow();
		KeyboardBridge::SleepMs(KeyboardBridge::kFocusSettleMs);
		KeyboardBridge::CapsLockGuard capsGuard;

		KeyboardBridge::ReturnToCommandLine();

		KeyboardBridge::SendString(callsign);
		KeyboardBridge::SendPresses({ KeyboardBridge::kNumpadPlus, KeyboardBridge::kBackspace });
		KeyboardBridge::SendString(value);
		KeyboardBridge::SendPresses({ KeyboardBridge::kBracketClose });
		KeyboardBridge::SleepMs(KeyboardBridge::kPostSendMs);

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (const std::exception& ex) {
		const std::string errorMsg = "Frequency Message Error: " + std::string(ex.what());
		CEXCDSBridge::SendEuroscopeMessage("PDC WARNING", errorMsg.c_str(), "UNKNOWN");
		OutputDebugString(errorMsg.c_str());
		PluginSentry::CaptureMessage(errorMsg);
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, errorMsg);
		}
		catch (...) {}
	}
}

void MessageHandler::SendRawTextMessage(sio::event& e)
{
	try {
		std::lock_guard<std::mutex> lock(KeyboardBridge::SendMutex());

		const std::string value = e.get_message()->get_map()["value"]->get_string();

		auto response = object_message::create();

		KeyboardBridge::FocusEuroScopeWindow();
		KeyboardBridge::SleepMs(KeyboardBridge::kFocusSettleMs);
		KeyboardBridge::CapsLockGuard capsGuard;

		KeyboardBridge::ReturnToCommandLine();

		KeyboardBridge::SendString(value);
		KeyboardBridge::SendPresses({ KeyboardBridge::kEnter });
		KeyboardBridge::SleepMs(KeyboardBridge::kPostSendMs);

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (const std::exception& ex) {
		const std::string errorMsg = "Raw Text Message Error: " + std::string(ex.what());
		CEXCDSBridge::SendEuroscopeMessage("PDC WARNING", errorMsg.c_str(), "UNKNOWN");
		OutputDebugString(errorMsg.c_str());
		PluginSentry::CaptureMessage(errorMsg);
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, errorMsg);
		}
		catch (...) {}
	}
}

void MessageHandler::HandoffTarget(sio::event& e)
{
	try {
		const std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		const std::string cjs = e.get_message()->get_map()["cjs"]->get_string();

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		const auto nextController = GetBridgeInstance()->ControllerSelectByPositionId(cjs.c_str());
		if (!nextController.IsValid()) {
			AckNotModifiedAndReject(e, response, "Target controller not found.");
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot handoff", "UNKNOWN");
			return;
		}

		const bool isAssigned = fp.InitiateHandoff(nextController.GetCallsign());
		if (!isAssigned) {
			AckNotModifiedAndReject(e, response, "Could not handoff target.");
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (const std::exception& ex) {
		const std::string errorMsg = "Handoff Error: " + std::string(ex.what());
		OutputDebugString(errorMsg.c_str());
		PluginSentry::CaptureMessage(errorMsg);
	}
}

EuroScopePlugIn::CFlightPlan MessageHandler::ResolveFlightPlanByCallsign(const std::string& callsign)
{
	std::string normalized = callsign;
	std::transform(normalized.begin(), normalized.end(), normalized.begin(),
		[](unsigned char c) { return static_cast<char>(std::toupper(c)); });

	CEXCDSBridge* bridge = CEXCDSBridge::GetInstance();
	EuroScopePlugIn::CFlightPlan fp = bridge->FlightPlanSelect(normalized.c_str());
	if (fp.IsValid()) {
		return fp;
	}

	EuroScopePlugIn::CRadarTarget rt = bridge->RadarTargetSelect(normalized.c_str());
	if (rt.IsValid() && rt.GetCorrelatedFlightPlan().IsValid()) {
		return rt.GetCorrelatedFlightPlan();
	}

	return fp;
}

bool MessageHandler::HandoffAcceptChecks(EuroScopePlugIn::CFlightPlan fp, sio::message::ptr response, sio::event& e)
{
	const std::string callsign = response->get_map()["callsign"]->get_string();

	if (!fp.IsValid()) {
		AckNotModifiedAndReject(e, response, "Flight plan not found.");
		CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot accept handoff.", "NO_FPLN");
		return false;
	}

	CEXCDSBridge* bridge = CEXCDSBridge::GetInstance();
	EuroScopePlugIn::CController me = bridge->ControllerMyself();
	const std::string myCjs = me.IsValid() ? ApiHelper::SafeString(me.GetPositionId()) : "";
	const std::string handoffTarget = ApiHelper::SafeString(fp.GetHandoffTargetControllerId());
	const int state = fp.GetState();
	const bool transferToMe =
		state == EuroScopePlugIn::FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ||
		(!myCjs.empty() && handoffTarget == myCjs);

	if (!transferToMe) {
		AckNotModifiedAndReject(e, response, "No inbound handoff to accept.");
		CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot accept handoff.", "NO_HO");
		return false;
	}

	return true;
}

bool MessageHandler::HandoffRefuseChecks(EuroScopePlugIn::CFlightPlan fp, sio::message::ptr response, sio::event& e)
{
	const std::string callsign = response->get_map()["callsign"]->get_string();

	if (!fp.IsValid()) {
		AckNotModifiedAndReject(e, response, "Flight plan not found.");
		CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot refuse handoff.", "NO_FPLN");
		return false;
	}

	const std::string handoffTarget = ApiHelper::SafeString(fp.GetHandoffTargetControllerId());
	const int state = fp.GetState();
	const bool activeHandoff =
		state == EuroScopePlugIn::FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ||
		state == EuroScopePlugIn::FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED ||
		!handoffTarget.empty();

	if (!activeHandoff) {
		AckNotModifiedAndReject(e, response, "No active handoff to refuse.");
		CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot refuse handoff.", "NO_HO");
		return false;
	}

	return true;
}

void MessageHandler::RefuseHandoff(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::transform(callsign.begin(), callsign.end(), callsign.begin(),
			[](unsigned char c) { return static_cast<char>(std::toupper(c)); });

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = ResolveFlightPlanByCallsign(callsign);
		if (!HandoffRefuseChecks(fp, response, e)) {
			return;
		}

		fp.RefuseHandoff();
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);

		EuroScopePlugIn::CFlightPlan updated = ResolveFlightPlanByCallsign(callsign);
		if (updated.IsValid()) {
			EmitFlightPlanPatch(updated, "FP_CTRL_UPDATE");
		}
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Refuse handoff error");
	}
}

void MessageHandler::AcceptHandoff(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::transform(callsign.begin(), callsign.end(), callsign.begin(),
			[](unsigned char c) { return static_cast<char>(std::toupper(c)); });

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = ResolveFlightPlanByCallsign(callsign);
		if (!fp.IsValid()) {
			AckNotModifiedAndReject(e, response, "Flight plan not found.");
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot accept handoff.", "NO_FPLN");
			return;
		}

		CEXCDSBridge* bridge = CEXCDSBridge::GetInstance();
		EuroScopePlugIn::CController me = bridge->ControllerMyself();
		const std::string myCjs = me.IsValid() ? ApiHelper::SafeString(me.GetPositionId()) : "";
		const std::string handoffTarget = ApiHelper::SafeString(fp.GetHandoffTargetControllerId());
		const int state = fp.GetState();
		const bool transferToMe =
			state == EuroScopePlugIn::FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ||
			(!myCjs.empty() && handoffTarget == myCjs);

		if (transferToMe) {
			fp.AcceptHandoff();
		}
		else {
			// VAATS may show Accept Handoff while ES HO state lags — fall back to assume.
			const bool ownedByOther =
				!fp.GetTrackingControllerIsMe() && strlen(fp.GetTrackingControllerId()) != 0;
			if (ownedByOther) {
				AckNotModifiedAndReject(e, response, "Aircraft is being tracked by another controller.");
				CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot accept handoff.", "ALREADY_TRACKED");
				return;
			}

			if (!fp.StartTracking()) {
				AckNotModifiedAndReject(e, response, "No inbound handoff and StartTracking failed.");
				CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot assume.", "UNKNOWN");
				return;
			}
		}

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);

		EuroScopePlugIn::CFlightPlan updated = ResolveFlightPlanByCallsign(callsign);
		if (updated.IsValid()) {
			EmitFlightPlanPatch(updated, "FP_CTRL_UPDATE");
		}
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Accept handoff error");
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, "Accept handoff exception.");
		}
		catch (...) {}
	}
}

void MessageHandler::RefuseCoordination(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		if (!fp.IsValid()) {
			AckNotModifiedAndReject(e, response, "Flight plan not found.");
			return;
		}

		fp.RefuseCoordination();
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Refuse coordination error");
	}
}

void MessageHandler::AcceptCoordination(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		if (!fp.IsValid()) {
			AckNotModifiedAndReject(e, response, "Flight plan not found.");
			return;
		}

		fp.AcceptCoordination();
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Accept coordination error");
	}
}

void MessageHandler::CorrelateTarget(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string id = e.get_message()->get_map()["es_id"]->get_string();

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());
		EuroScopePlugIn::CRadarTarget rt = CEXCDSBridge::GetInstance()->RadarTargetSelect(id.c_str());

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		if (!fp.IsValid() || !rt.IsValid()) {
			AckNotModifiedAndReject(e, response, "Flight plan or radar target not found.");
			return;
		}

		fp.CorrelateWithRadarTarget(rt);
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Correlate target error");
	}
}

void MessageHandler::DecorrelateTarget(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();

		EuroScopePlugIn::CRadarTarget rt = CEXCDSBridge::GetInstance()->RadarTargetSelect(callsign.c_str());

		auto response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		if (!rt.IsValid()) {
			AckNotModifiedAndReject(e, response, "Radar target not found.");
			return;
		}

		rt.Uncorrelate();
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Decorrelate target error");
	}
}

void MessageHandler::UpdateScratchPad(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string value = e.get_message()->get_map()["value"]->get_string();

		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned = false;

		try {
			isAssigned = fp.GetControllerAssignedData().SetScratchPadString(value.c_str());
		}
		catch (...) {
			AckNotModifiedAndReject(e, response, "Exception thrown when attempting to modify scratchpad.");
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify scratchpad.", "UNKNOWN");
			return;
		}

		if (!isAssigned) {
			AckNotModifiedAndReject(e, response, "The scratchpad was not modified.");
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update scratchpad error");
	}
}

void MessageHandler::UpdateRoute(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string value = e.get_message()->get_map()["value"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned = fp.GetFlightPlanData().SetRoute(value.c_str());

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		fp.GetFlightPlanData().AmendFlightPlan();

		// Include extracted route points so VAATS Display Route updates immediately.
		EmitFlightPlanPatch(fp, "FP_PLAN_UPDATE", -1, nullptr, nullptr, true);
		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update route error");
	}
}

void MessageHandler::UpdateAircraftState(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string etd = e.get_message()->get_map()["etd"]->get_string();
		std::string ete_hours = e.get_message()->get_map()["ete_hours"]->get_string();
		std::string ete_mins = e.get_message()->get_map()["ete_mins"]->get_string();
		std::string depart = e.get_message()->get_map()["depart"]->get_string();
		std::string dest = e.get_message()->get_map()["dest"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		if (etd.size() == 4) {
			fp.GetFlightPlanData().SetEstimatedDepartureTime(etd.c_str());
		}

		if (ete_hours.size() == 2 && ete_mins.size() == 2) {
			fp.GetFlightPlanData().SetEnrouteHours(ete_hours.c_str());
			fp.GetFlightPlanData().SetEnrouteMinutes(ete_mins.c_str());
		}

		if (depart.size() == 4) {
			fp.GetFlightPlanData().SetOrigin(depart.c_str());
		}

		if (dest.size() == 4) {
			fp.GetFlightPlanData().SetDestination(dest.c_str());
		}

		fp.GetFlightPlanData().AmendFlightPlan();

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update departure time error");
	}
}

void MessageHandler::UpdateDepartureTime(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string value = e.get_message()->get_map()["value"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned = fp.GetFlightPlanData().SetEstimatedDepartureTime(value.c_str());

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		fp.GetFlightPlanData().AmendFlightPlan();

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update departure time error");
	}
}

void MessageHandler::UpdateAltitude(sio::event& e)
{
	try {
		auto& payload = e.get_message()->get_map();
		std::string callsign = payload["callsign"]->get_string();
		int cleared = payload["cleared"]->get_int();
		int final = payload["final"]->get_int();
		int coordinated = payload["coordinated"]->get_int();

		// VAATS sends `entry`; older payloads used `enter`. -1 means no change.
		int entry = -1;
		try {
			if (payload.count("entry") && payload["entry"]) {
				entry = payload["entry"]->get_int();
			}
		}
		catch (...) {}
		if (entry == -1) {
			try {
				if (payload.count("enter") && payload["enter"]) {
					entry = payload["enter"]->get_int();
					if (!entry) entry = -1;
				}
			}
			catch (...) {}
		}

		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		if (cleared != -1) {
			fp.GetControllerAssignedData().SetClearedAltitude(cleared);
		}

		if (final != -1) {
			fp.GetFlightPlanData().SetFinalAltitude(final);
			fp.GetControllerAssignedData().SetFinalAltitude(final);
		}

		EuroScopePlugIn::CController next = CEXCDSBridge::GetInstance()->ControllerSelect(fp.GetCoordinatedNextController());
		if (coordinated != -1 && next.IsValid()) {
			fp.InitiateCoordination(fp.GetCoordinatedNextController(), fp.GetNextCopxPointName(), coordinated);
		}

		EuroScopePlugIn::CController tracking = CEXCDSBridge::GetInstance()->ControllerSelectByPositionId(fp.GetTrackingControllerId());
		if (entry != -1 && tracking.IsValid()) {
			fp.InitiateCoordination(fp.GetTrackingControllerId(), fp.GetEntryCoordinationPointName(), entry);
		}

		fp.GetFlightPlanData().AmendFlightPlan();

		EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		CEXCDSBridge::SendEuroscopeMessage("ALT WARNING", "Cannot modify.", "UNKNOWN");
		OutputDebugString("EXCDS Error: Update altitude error");
	}
}

void MessageHandler::InitiateCoordination(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string point = e.get_message()->get_map()["point"]->get_string();
		int altitude = e.get_message()->get_map()["altitude"]->get_int();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!fp.IsValid()) {
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "Flight Plan not found");
			return;
		}

		bool isAssigned = false;

		std::string controller = fp.GetCoordinatedNextController();
		if (!fp.GetTrackingControllerIsMe()) {
			controller = fp.GetTrackingControllerCallsign();
		}

		if (controller.length() > 0) {
			isAssigned = fp.InitiateCoordination(controller.c_str(), point.c_str(), altitude);
		}

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update speed error");
	}
}

void MessageHandler::UpdateSpeed(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string id = e.get_message()->get_map()["id"]->get_string();
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		int assignedMach = e.get_message()->get_map()["assigned_mach"]->get_int();
		int assignedSpeed = e.get_message()->get_map()["assigned_speed"]->get_int();
		int filedSpeed = e.get_message()->get_map()["filed_speed"]->get_int();

		// Unused for now 
		//std::string ifrString = e.get_message()->get_map()["ifrString"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned = false;
		auto& controllerData = fp.GetControllerAssignedData();

		if (assignedMach > 0) {
			isAssigned = controllerData.SetAssignedMach(assignedMach);
		}
		else if (assignedSpeed > 0) {
			isAssigned = controllerData.SetAssignedSpeed(assignedSpeed);
		}
		else {
			// Clear assigned speed/mach (RESUME, MCS, BFS)
			bool clearedSpeed = controllerData.SetAssignedSpeed(0);
			bool clearedMach = controllerData.SetAssignedMach(0);
			isAssigned = clearedSpeed || clearedMach;
		}

		// Assign the filed speed, if provided
		if (filedSpeed > 0) {
			isAssigned = fp.GetFlightPlanData().SetTrueAirspeed(filedSpeed) || isAssigned;
		}

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update speed error");
	}
}

void MessageHandler::UpdateFlightPlan(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string flightRules = e.get_message()->get_map()["flight_rules"]->get_string();
		std::string acType = e.get_message()->get_map()["aircraft_type"]->get_string();
		std::string origin = e.get_message()->get_map()["origin"]->get_string();
		std::string destination = e.get_message()->get_map()["destination"]->get_string();
		int altitude = e.get_message()->get_map()["altitude"]->get_int();
		int speed = e.get_message()->get_map()["speed"]->get_int();
		std::string etehours = e.get_message()->get_map()["etehours"]->get_string();
		std::string eteminutes = e.get_message()->get_map()["eteminutes"]->get_string();
		std::string etd = e.get_message()->get_map()["etd"]->get_string();
		std::string route = e.get_message()->get_map()["route"]->get_string();
		std::string remarks = e.get_message()->get_map()["remarks"]->get_string();
		std::string scratchpad = e.get_message()->get_map()["scratchpad"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		// Assign data
		fp.GetFlightPlanData().SetAircraftInfo(acType.c_str());
		fp.GetFlightPlanData().SetOrigin(origin.c_str());
		fp.GetFlightPlanData().SetDestination(destination.c_str());
		fp.GetFlightPlanData().SetFinalAltitude(altitude);
		fp.GetControllerAssignedData().SetFinalAltitude(altitude);
		fp.GetFlightPlanData().SetTrueAirspeed(speed);
		fp.GetFlightPlanData().SetEnrouteHours(etehours.c_str());
		fp.GetFlightPlanData().SetEnrouteMinutes(eteminutes.c_str());
		fp.GetFlightPlanData().SetRoute(route.c_str());
		fp.GetFlightPlanData().SetEstimatedDepartureTime(etd.c_str());
		fp.GetFlightPlanData().SetRemarks(remarks.c_str());
		fp.GetControllerAssignedData().SetScratchPadString(scratchpad.c_str());

		if (strcmp(flightRules.c_str(), "I") == 0 || strcmp(flightRules.c_str(), "V") == 0)
			fp.GetFlightPlanData().SetPlanType(flightRules.c_str());


		fp.GetFlightPlanData().AmendFlightPlan();

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update Flight Plan error");
	}
}

void MessageHandler::UpdateAircraftStatus(sio::event& e)
{
	try {
		// Parse data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string status = e.get_message()->get_map()["status"]->get_string();
		std::string departureTime = e.get_message()->get_map()["departure_time"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool success = MessageHandler::StatusAssign(status, fp, departureTime);

		fp.GetFlightPlanData().AmendFlightPlan();

		if (success) {
			EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
			response->get_map()["modified"] = bool_message::create(true);
			e.put_ack_message(response);
		}
		else {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
		}
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update Aircraft Status error");
	}
}

void MessageHandler::UpdateTrackingStatus(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::transform(callsign.begin(), callsign.end(), callsign.begin(),
			[](unsigned char c) { return static_cast<char>(std::toupper(c)); });
		bool assumed = e.get_message()->get_map()["assumed"]->get_bool();

		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = ResolveFlightPlanByCallsign(callsign);

		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned = assumed ? fp.StartTracking() : fp.EndTracking();

		if (!isAssigned) {
			AckNotModifiedAndReject(e, response, assumed ? "StartTracking failed." : "EndTracking failed.");
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		// Ownership flags can lag the bool return — trust Start/EndTracking success
		// and push a patch; do not hard-reject on a stale re-read.
		fp = ResolveFlightPlanByCallsign(callsign);
		if (fp.IsValid()) {
			EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
		}

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update tracking status error");
		try {
			auto response = object_message::create();
			AckNotModifiedAndReject(e, response, "Update tracking status exception.");
		}
		catch (...) {}
	}
}

void MessageHandler::PushFlightStrip(sio::event& e)
{
	try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string targetController = e.get_message()->get_map()["cjs"]->get_string();

		CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();

		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = bridgeInstance->FlightPlanSelect(callsign.c_str());
		if (!fp.IsValid()) {
			AckNotModifiedAndReject(e, response, "Flight plan not found.");
			return;
		}

		EuroScopePlugIn::CController ctrlr = bridgeInstance->ControllerSelectByPositionId(targetController.c_str());
		if (!ctrlr.IsValid()) {
			ctrlr = bridgeInstance->ControllerSelect(targetController.c_str());
		}

		if (ctrlr.IsValid()) {
			fp.PushFlightStrip(ctrlr.GetCallsign());
		}
		else {
			fp.PushFlightStrip(targetController.c_str());
		}

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Failed to push flight strip");
	}
}

void MessageHandler::UpdateAnnotation(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string text = e.get_message()->get_map()["text"]->get_string();
		int index = e.get_message()->get_map()["index"]->get_int();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		fp.GetControllerAssignedData().SetFlightStripAnnotation(index, text.c_str());

		EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update annotation error");
	}
}

void MessageHandler::UpdateSquawk(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string prefix = e.get_message()->get_map()["prefix"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned;

		std::string newCode = SquawkGenerator(prefix);

		OutputDebugString(newCode.c_str());

		isAssigned = fp.GetControllerAssignedData().SetSquawk(newCode.c_str());

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");
		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		response->get_map()["squawk"] = string_message::create(newCode);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update squawk error");
	}
}

void MessageHandler::UpdateDirectTo(sio::event& e)
{
	try {
		// Get aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		int altitude = e.get_message()->get_map()["altitude"]->get_int();
		std::string newDestination = e.get_message()->get_map()["new_destination"]->get_string();
		std::string route = e.get_message()->get_map()["route"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		bool isAssigned = true;

		if (strcmp(newDestination.c_str(), "") != 0)
		{
			fp.GetFlightPlanData().SetDestination(newDestination.c_str());

			MessageHandler::DirectTo(route, fp, true);
		}
		else if (route.substr(0, 3) == "DCT")
		{
			MessageHandler::DirectTo(route, fp, true);
		}
		else
		{
			fp.GetFlightPlanData().SetRoute(route.c_str());
		}

		if (altitude > 0)
			fp.GetControllerAssignedData().SetClearedAltitude(altitude);

		fp.GetFlightPlanData().AmendFlightPlan();

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update direct to error");
	}
}

void MessageHandler::UpdateTime(sio::event& e)
{
	try {
		// Gate aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string time = e.get_message()->get_map()["time"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		fp.GetControllerAssignedData().SetScratchPadString("DEPA");
		bool isAssigned = fp.GetFlightPlanData().SetActualDepartureTime(time.c_str());
		fp.GetControllerAssignedData().SetScratchPadString("");

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update time error");
	}
}

void MessageHandler::UpdateCommuncationType(sio::event& e)
{
	try {
		// Gate aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string type = e.get_message()->get_map()["type"]->get_string();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		char val = fp.GetControllerAssignedData().GetCommunicationType();
		if (strcmp(type.c_str(), "V") == 0) val = 'V';
		else if (strcmp(type.c_str(), "T") == 0) val = 'T';
		else if (strcmp(type.c_str(), "R") == 0) val = 'R';

		bool isAssigned = fp.GetControllerAssignedData().SetCommunicationType(val);

		if (!isAssigned) {
			e.put_ack_message(NotModified(response, "Unknown reason."));

			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
			return;
		}

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Update time error");
	}
}

void MessageHandler::HandleNewFlightPlan(sio::event& e)
{
	try {
		// Gate aircraft data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		std::string type = e.get_message()->get_map()["type"]->get_string();
		std::string origin = e.get_message()->get_map()["origin"]->get_string();
		std::string dest = e.get_message()->get_map()["dest"]->get_string();
		std::string route = e.get_message()->get_map()["route"]->get_string();
		std::string fpType = e.get_message()->get_map()["fpType"]->get_string();
		int alt = e.get_message()->get_map()["alt"]->get_int();

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Is the flight plan valid?
		if (!FlightPlanChecks(fp, response, e)) {
			return;
		}

		fp.GetFlightPlanData().SetAircraftInfo(type.c_str());
		fp.GetFlightPlanData().SetOrigin(origin.c_str());
		fp.GetFlightPlanData().SetDestination(dest.c_str());
		fp.GetFlightPlanData().SetRoute(route.c_str());
		fp.GetFlightPlanData().SetPlanType(fpType.c_str());
		fp.GetFlightPlanData().SetEnrouteHours("0");
		fp.GetFlightPlanData().SetEnrouteMinutes("00");
		fp.GetFlightPlanData().SetEstimatedDepartureTime("0000");
		fp.GetFlightPlanData().SetFinalAltitude(alt);
		fp.GetControllerAssignedData().SetFinalAltitude(alt);

		fp.GetFlightPlanData().AmendFlightPlan();

		//if (!isAssigned) {
		//	e.put_ack_message(NotModified(response, "Unknown reason."));

		//	CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot modify.", "UNKNOWN");
		//	return;
		//}

		message::ptr fpData = object_message::create();
		if (PrepareFlightPlanDataResponse(fp, fpData, true)) {
			AppendFlightPlanEsTracking(fp, fpData);
			CEXCDSBridge::EmitSafe("SEND_FP_DATA", fpData);
		}

		// Tell EXCDS the change is done
		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Failed to create NEW FLIGHT PLAN");
	}
}

void MessageHandler::SyncAnnotations(sio::event& e)  
{  
    try {
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
        const auto annotations = e.get_message()->get_map()["annotations"]->get_vector();

		if (annotations.size() != 6) {
			OutputDebugString("EXCDS Error: Failed to sync annotations - annotation size disagree");
			message::ptr response = object_message::create();
			try {
				response->get_map()["callsign"] = string_message::create(
					e.get_message()->get_map()["callsign"]->get_string()
				);
			}
			catch (...) {}
			AckNotModifiedAndReject(e, response, "Annotation payload size mismatch.");
			return;
		}

        std::vector<std::string> annotationStrings;
        annotationStrings.reserve(annotations.size());

		for (const auto& annotation : annotations) {
			if (annotation->get_flag() == sio::message::flag_string)
				annotationStrings.push_back(annotation->get_string());
			else
				annotationStrings.push_back("");
		}

		EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelect(callsign.c_str());

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);
		if (!FlightPlanChecks(fp, response, e)) return;

		fp.GetControllerAssignedData().SetFlightStripAnnotation(1, annotationStrings[0].c_str());
		fp.GetControllerAssignedData().SetFlightStripAnnotation(2, annotationStrings[1].c_str());
		fp.GetControllerAssignedData().SetFlightStripAnnotation(3, annotationStrings[2].c_str());
		fp.GetControllerAssignedData().SetFlightStripAnnotation(4, annotationStrings[3].c_str());
		fp.GetControllerAssignedData().SetFlightStripAnnotation(5, annotationStrings[4].c_str());
		fp.GetControllerAssignedData().SetFlightStripAnnotation(7, annotationStrings[5].c_str());

		// Local annotations are already written — acknowledge even if no controllers to push.
		EmitFlightPlanPatch(fp, "FP_CTRL_UPDATE");

		const auto ctrls = e.get_message()->get_map()["controllers"]->get_vector();

		if (ctrls.size() > 0) {
			std::vector<std::string> controllers;
			controllers.reserve(ctrls.size());

			for (const auto& c : ctrls) {
				if (c->get_flag() == sio::message::flag_string)
					controllers.push_back(c->get_string());
				else
					controllers.push_back("");
			}

			for (const auto& controller : controllers) {
				if (controller.empty()) continue;
				EuroScopePlugIn::CController ctrlr = CEXCDSBridge::GetInstance()->ControllerSelectByPositionId(controller.c_str());
				if (ctrlr.IsValid()) {
					fp.PushFlightStrip(ctrlr.GetPositionId());
				}
				else {
					OutputDebugString(("Failed to push strip to controller " + controller + ", invalid controller").c_str());
				}
			}
		}
		else {
			OutputDebugString("Annotation sync: no controllers to push (local annotations applied)");
		}

		response->get_map()["modified"] = bool_message::create(true);
		e.put_ack_message(response);
    } catch (const std::exception& ex) {  
        const std::string errorMsg = "Failed to sync annotations: " + std::string(ex.what());  
        OutputDebugString(errorMsg.c_str());
        PluginSentry::CaptureMessage(errorMsg);  
    } catch (...) {  
        OutputDebugString("Failed to sync annotations: Unknown error");  
    }  
}

#pragma endregion

/**
* ---------------------------
* Requesting methods
*
* For EXCDS to ask for information.
* ---------------------------
*/

#pragma region Request_Methods

void MessageHandler::RequestAllAircraft(sio::event& e)
{
	try {
		CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();
		EuroScopePlugIn::CFlightPlan flightPlan = bridgeInstance->FlightPlanSelectFirst();

		sio::message::ptr arrayMessage = sio::array_message::create();
		const bool sendAll = SendsAllFlightPlans();

		while (flightPlan.IsValid()) {
			if (flightPlan.GetState() == 0 && !sendAll) {
				flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
				continue;
			}

			sio::message::ptr response = sio::object_message::create();
			// "Request all" should include full route/points so VAATS can
			// rebuild sector timing and ETA projections from complete data.
			if (!MessageHandler::PrepareFlightPlanDataResponse(flightPlan, response, true)) {
				flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
				continue;
			}
			MessageHandler::AppendFlightPlanEsTracking(flightPlan, response);

			arrayMessage->get_vector().push_back(response);

			flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
		}

		CEXCDSBridge::EmitSafe("MASS_SEND_FP_DATA", arrayMessage);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Failed to request all aircraft");
	}
}

void MessageHandler::RequestAircraftByCallsign(sio::event& e)
{
	try {
		// Parse data from EXCDS
		std::string callsign = e.get_message()->get_map()["callsign"]->get_string();
		EuroScopePlugIn::CFlightPlan fp = ResolveFlightPlanByCallsign(callsign);

		OutputDebugString(callsign.c_str());
		OutputDebugString("-test\n");

		// Init Response
		message::ptr response = object_message::create();
		response->get_map()["callsign"] = string_message::create(callsign);

		if (!fp.IsValid())
		{
			CEXCDSBridge::SendEuroscopeMessage(callsign.c_str(), "Cannot find aircraft.", "AC_NT_FND");
			// Emit a definitive miss so VAATS can clear pending search UI
			// instead of waiting forever for a strip that will never arrive.
			response->get_map()["success"] = bool_message::create(false);
			response->get_map()["error"] = string_message::create("AC_NT_FND");
			CEXCDSBridge::EmitSafe("SEND_FP_DATA", response);
			return;
		}

		// Prefer the FP's real callsign when correlate fallback resolved a different key.
		const std::string resolvedCallsign = ApiHelper::SafeString(fp.GetCallsign());
		if (!resolvedCallsign.empty()) {
			response->get_map()["callsign"] = string_message::create(resolvedCallsign);
		}

		const bool prepared = MessageHandler::PrepareFlightPlanDataResponse(fp, response, true);
		if (prepared) {
			MessageHandler::AppendFlightPlanEsTracking(fp, response);
		}
		CEXCDSBridge::EmitSafe("SEND_FP_DATA", response);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Failed to request a/c by callsign");
	}
}

void MessageHandler::RequestAircraftByDestination(sio::event& e)
{
	try {
		std::string destination = e.get_message()->get_map()["destination"]->get_string();
		std::transform(destination.begin(), destination.end(), destination.begin(),
			[](unsigned char c) { return static_cast<char>(std::toupper(c)); });

		if (destination.empty()) {
			OutputDebugString("EXCDS Error: REQUEST_FP_DATA_DESTINATION missing destination");
			return;
		}

		CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();
		EuroScopePlugIn::CFlightPlan flightPlan = bridgeInstance->FlightPlanSelectFirst();

		sio::message::ptr arrayMessage = sio::array_message::create();
		const bool sendAll = SendsAllFlightPlans();

		while (flightPlan.IsValid()) {
			if (flightPlan.GetState() == 0 && !sendAll) {
				flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
				continue;
			}

			const std::string fpDest = ApiHelper::SafeString(
				flightPlan.GetFlightPlanData().GetDestination());
			std::string fpDestUpper = fpDest;
			std::transform(fpDestUpper.begin(), fpDestUpper.end(), fpDestUpper.begin(),
				[](unsigned char c) { return static_cast<char>(std::toupper(c)); });

			if (fpDestUpper != destination) {
				flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
				continue;
			}

			sio::message::ptr response = sio::object_message::create();
			if (!MessageHandler::PrepareFlightPlanDataResponse(flightPlan, response, true)) {
				flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
				continue;
			}
			MessageHandler::AppendFlightPlanEsTracking(flightPlan, response);

			arrayMessage->get_vector().push_back(response);

			flightPlan = bridgeInstance->FlightPlanSelectNext(flightPlan);
		}

		CEXCDSBridge::EmitSafe("MASS_SEND_FP_DATA", arrayMessage);
	}
	catch (...) {
		OutputDebugString("EXCDS Error: Failed to request aircraft by destination");
	}
}

void MessageHandler::AppendFlightPlanEsTracking(EuroScopePlugIn::CFlightPlan fp, message::ptr response)
{
	if (!fp.IsValid()) return;

	CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();
	const std::string trackingCjs = ApiHelper::SafeString(fp.GetTrackingControllerId());
	std::string nextCjs = "";
	EuroScopePlugIn::CController nextController = bridgeInstance->ControllerSelect(fp.GetCoordinatedNextController());
	if (nextController.IsValid()) {
		nextCjs = ApiHelper::SafeString(nextController.GetPositionId());
	}

	const std::string handoffCjs = ApiHelper::SafeString(fp.GetHandoffTargetControllerId());

	response->get_map()["es_tracking"] = object_message::create();
	response->get_map()["es_tracking"]->get_map()["controller_tracking_state"] = int_message::create(fp.GetState());
	response->get_map()["es_tracking"]->get_map()["tracking_controller"] = string_message::create(trackingCjs);
	response->get_map()["es_tracking"]->get_map()["next_controller"] = string_message::create(nextCjs);
	response->get_map()["es_tracking"]->get_map()["handoff_controller"] = string_message::create(handoffCjs);
}

void MessageHandler::EmitFlightPlanPatch(
	EuroScopePlugIn::CFlightPlan fp,
	const char* eventName,
	int controllerDataType,
	const char* pushedBy,
	const char* pushedTo,
	boolean includePoints)
{
	if (!fp.IsValid()) return;

	sio::message::ptr response = sio::object_message::create();
	if (!PrepareFlightPlanDataResponse(fp, response, includePoints)) {
		return;
	}
	AppendFlightPlanEsTracking(fp, response);

	if (controllerDataType >= 0) {
		response->get_map()["datatype"] = int_message::create(controllerDataType);
	}
	if (pushedBy) {
		response->get_map()["pushed_by"] = string_message::create(pushedBy);
	}
	if (pushedTo) {
		response->get_map()["pushed_to"] = string_message::create(pushedTo);
	}

	CEXCDSBridge::EmitSafe(eventName, response);
}

void MessageHandler::PrepareRadarTargetPositionResponse(EuroScopePlugIn::CRadarTarget rt, message::ptr response)
{
	try {
		if (!rt.GetPosition().IsValid()) return;

		std::string actualCallsign = rt.GetCallsign();
		std::string correlatedCallsign = "";
		bool isCorrelated = false;
		std::string hocjs = "";
		std::string cjs = "";
		std::string nextCjs = "";
		int trackingState = EuroScopePlugIn::FLIGHT_PLAN_STATE_NON_CONCERNED;

		if (rt.GetCorrelatedFlightPlan().IsValid()) {
			EuroScopePlugIn::CFlightPlan fp = rt.GetCorrelatedFlightPlan();
			isCorrelated = true;
			correlatedCallsign = fp.GetCallsign();
			trackingState = fp.GetState();
			cjs = fp.GetTrackingControllerId();
			hocjs = fp.GetHandoffTargetControllerId();

			CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();
			EuroScopePlugIn::CController nextController = bridgeInstance->ControllerSelect(fp.GetCoordinatedNextController());
			if (nextController.IsValid()) {
				nextCjs = nextController.GetPositionId();
			}
		}

		int modec = 0;
		if (rt.GetPosition().GetFlightLevel() >= 18000)
			modec = (rt.GetPosition().GetFlightLevel() + 50) / 100;
		else
			modec = (rt.GetPosition().GetPressureAltitude() + 50) / 100;

		response->get_map()["id"] = string_message::create(rt.GetSystemID());
		response->get_map()["actual_callsign"] = string_message::create(actualCallsign);

		response->get_map()["position"] = object_message::create();
		response->get_map()["position"]->get_map()["lat"] = double_message::create(rt.GetPosition().GetPosition().m_Latitude);
		response->get_map()["position"]->get_map()["long"] = double_message::create(rt.GetPosition().GetPosition().m_Longitude);

		response->get_map()["radar"] = object_message::create();
		response->get_map()["radar"]->get_map()["ssr"] = string_message::create(rt.GetPosition().GetSquawk());
		response->get_map()["radar"]->get_map()["altitude"] = int_message::create(modec);
		response->get_map()["radar"]->get_map()["vertical_speed"] = int_message::create(rt.GetVerticalSpeed());
		response->get_map()["radar"]->get_map()["ground_speed"] = int_message::create(rt.GetGS());
		response->get_map()["radar"]->get_map()["track"] = int_message::create(rt.GetPosition().GetReportedHeadingTrueNorth());
		response->get_map()["radar"]->get_map()["radar_flags"] = int_message::create(rt.GetPosition().GetRadarFlags());

		response->get_map()["general"] = object_message::create();
		response->get_map()["general"]->get_map()["callsign"] = string_message::create(actualCallsign);
		response->get_map()["general"]->get_map()["handoff_cjs"] = string_message::create(hocjs);
		response->get_map()["general"]->get_map()["cjs"] = string_message::create(cjs);

		response->get_map()["internal"] = object_message::create();
		response->get_map()["internal"]->get_map()["corr_callsign"] = string_message::create(correlatedCallsign);
		response->get_map()["internal"]->get_map()["controller_tracking_state"] = int_message::create(trackingState);
		response->get_map()["internal"]->get_map()["next_cjs"] = string_message::create(nextCjs);
		response->get_map()["internal"]->get_map()["reported_gs"] = int_message::create(rt.GetPosition().GetReportedGS());

		response->get_map()["mods"] = object_message::create();
		response->get_map()["mods"]->get_map()["correlated"] = bool_message::create(isCorrelated);
		response->get_map()["mods"]->get_map()["ident"] = bool_message::create(rt.GetPosition().GetTransponderI());
		response->get_map()["mods"]->get_map()["mode_c"] = bool_message::create(rt.GetPosition().GetTransponderC());
	}
	catch (...) {
		OutputDebugString("EXCDS Error: PrepareRadarTargetPositionResponse failed");
	}
}

bool MessageHandler::SendsAllFlightPlans()
{
	EuroScopePlugIn::CController me = CEXCDSBridge::GetInstance()->ControllerMyself();
	if (!me.IsValid()) return false;

	// 1 = FSS, 2 = DEL, 3 = GND, 4 = TWR, 5 = APP/DEP, 6 = CTR.
	const int facility = me.GetFacility();
	return facility > 1 && facility < 5;
}

bool MessageHandler::PrepareFlightPlanDataResponse(EuroScopePlugIn::CFlightPlan fp, message::ptr response, boolean full)
{
	const std::string callsign = ApiHelper::SafeString(fp.GetCallsign());

	auto markFailure = [&](const char* reason) -> bool {
		response->get_map()["success"] = bool_message::create(false);
		response->get_map()["error"] = string_message::create(reason);
		CEXCDSBridge::SendEuroscopeMessage(
			callsign.c_str(),
			"Error: Flight plan not valid",
			"FP INVALID"
		);
#if _DEBUG
		const std::string debugMessage =
			"EXCDS FP serialize failed [" + callsign + "]: " + reason + "\n";
		OutputDebugString(debugMessage.c_str());
#endif
		return false;
	};

	if (!fp.IsValid()) {
		return markFailure("FP_NOT_VALID");
	}

	char buf[100];
	struct tm newTime;
	time_t t = time(0);

	localtime_s(&newTime, &t);
	std::strftime(buf, 100, "%Y-%m-%d %H:%M:%S", &newTime);
	response->get_map()["timestamp"] = string_message::create(buf);

	CEXCDSBridge* bridgeInstance = CEXCDSBridge::GetInstance();

	try {
		// Callsign
		response->get_map()["callsign"] = string_message::create(callsign);

		bool isConnected = bridgeInstance->RadarTargetSelect(callsign.c_str()).IsValid();
		response->get_map()["connected"] = bool_message::create(isConnected);

		// Aircraft
		std::string acType = ApiHelper::SafeString(fp.GetFlightPlanData().GetAircraftFPType());
		std::string aircraftInfo = ApiHelper::SafeString(fp.GetFlightPlanData().GetAircraftInfo());
		const ResolvedAircraftCapabilities caps = AircraftInfoParser::Resolve(
			aircraftInfo,
			acType,
			fp.GetFlightPlanData().GetAircraftWtc(),
			fp.GetFlightPlanData().GetCapibilities(),
			fp.GetFlightPlanData().IsRvsm());

		if (!caps.type.empty()) {
			acType = caps.type;
		}

		std::string equipment = caps.equip;
		std::string wtcat(1, caps.wtcat);
		std::string typeString = std::string(1, caps.wtcat) + "/" + acType + "/" + equipment;

		std::string engine = "";

		switch (fp.GetFlightPlanData().GetEngineType()) {
		case 'J':
			engine = "J";
			break;
		case 'T':
			engine = "T";
			break;
		case 'P':
		case 'E':
			engine = "P";
			break;
		default:
			engine = "J";
			break;
		}

		response->get_map()["aircraft"] = object_message::create();
		response->get_map()["aircraft"]->get_map()["abbr"] = string_message::create(typeString);
		response->get_map()["aircraft"]->get_map()["engine"] = string_message::create(engine);
		response->get_map()["aircraft"]->get_map()["equip"] = string_message::create(equipment);
		response->get_map()["aircraft"]->get_map()["icao"] = string_message::create(acType);
		response->get_map()["aircraft"]->get_map()["wtcat"] = string_message::create(wtcat);
		response->get_map()["aircraft"]->get_map()["nav"] = ApiHelper::SafeStringMessage(fp.GetFlightPlanData().GetAircraftInfo());

		// Annotations
		std::string ann1 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(0));
		std::string ann2 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(1));
		std::string ann3 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(2));
		std::string ann4 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(3));
		std::string ann5 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(4));
		std::string ann6 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(5));
		std::string ann7 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(6));
		std::string ann8 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(7));
		std::string ann9 = ApiHelper::SafeString(fp.GetControllerAssignedData().GetFlightStripAnnotation(8));

		response->get_map()["annotations"] = object_message::create();
		response->get_map()["annotations"]->get_map()["0"] = string_message::create(ann1);
		response->get_map()["annotations"]->get_map()["1"] = string_message::create(ann2);
		response->get_map()["annotations"]->get_map()["2"] = string_message::create(ann3);
		response->get_map()["annotations"]->get_map()["3"] = string_message::create(ann4);
		response->get_map()["annotations"]->get_map()["4"] = string_message::create(ann5);
		response->get_map()["annotations"]->get_map()["5"] = string_message::create(ann6);
		response->get_map()["annotations"]->get_map()["6"] = string_message::create(ann7);
		response->get_map()["annotations"]->get_map()["7"] = string_message::create(ann8);
		response->get_map()["annotations"]->get_map()["8"] = string_message::create(ann9);

		// Altitude Information
		int final = fp.GetControllerAssignedData().GetFinalAltitude();
		if (final == 0)
			final = fp.GetFlightPlanData().GetFinalAltitude();

		int planned = fp.GetFlightPlanData().GetFinalAltitude();

		std::string filedAltString;
		if (final == 0)
			filedAltString = "fld";
		else if (final < 18000)
			filedAltString = "A" + std::to_string(final / 100);
		else
			filedAltString = "F" + std::to_string(final / 100);

		int clearedAlt = fp.GetControllerAssignedData().GetClearedAltitude();
		std::string clearedAltString;

		if (clearedAlt == 0) 
			clearedAltString = std::to_string(final / 100); // At flight-plan altitude
		else if (clearedAlt == 1)
			clearedAltString = "CAPR"; // Cleared for an approach
        else if (clearedAlt == 2)
			clearedAltString = "B"; // Cleared out of controlled airspace
		else if (clearedAlt == 3)
			clearedAltString = "B"; // Legacy out-of-control code
		else
			clearedAltString = std::to_string(clearedAlt / 100);

		response->get_map()["altitude"] = object_message::create();
		response->get_map()["altitude"]->get_map()["cleared"] = object_message::create();
		response->get_map()["altitude"]->get_map()["cleared"]->get_map()["abbr"] = string_message::create(clearedAltString);
		response->get_map()["altitude"]->get_map()["cleared"]->get_map()["value"] = int_message::create(clearedAlt);
		response->get_map()["altitude"]->get_map()["final"] = object_message::create();
		response->get_map()["altitude"]->get_map()["final"]->get_map()["abbr"] = string_message::create(filedAltString);
		response->get_map()["altitude"]->get_map()["final"]->get_map()["value"] = int_message::create(final);
		response->get_map()["altitude"]->get_map()["planned"] = int_message::create(planned);

		// Tower and below stay at tracking state 0 when someone above is online.
		// Still attach correlated radar and route detail for those positions.
		const bool sendAll = SendsAllFlightPlans();

		if (
			fp.GetCorrelatedRadarTarget().IsValid() &&
			fp.GetCorrelatedRadarTarget().GetPosition().IsValid() &&
			fp.GetCorrelatedRadarTarget().GetPosition().GetRadarFlags() > 1 &&
			(fp.GetState() > 0 || sendAll)
		) {
			EuroScopePlugIn::CRadarTarget rt = fp.GetCorrelatedRadarTarget();

			int modec = 0;
			if (rt.GetPosition().GetFlightLevel() >= 18000)
				modec = (rt.GetPosition().GetFlightLevel() + 50) / 100;
			else
				modec = (rt.GetPosition().GetPressureAltitude() + 50) / 100;

			int vs = rt.GetVerticalSpeed();

			response->get_map()["altitude"]->get_map()["mode_c"] = int_message::create(modec);
			response->get_map()["altitude"]->get_map()["vsr"] = int_message::create(vs);

			bool altError = false;
			int compareAltHundreds = clearedAlt / 100;
			if (clearedAlt == 0)
				compareAltHundreds = final / 100;
			if (clearedAlt != 1 && clearedAlt != 2 && clearedAlt != 3) {
				if ((modec > compareAltHundreds + 2 || modec < compareAltHundreds - 2)) {
					altError = true;
				}
			}

			response->get_map()["altitude"]->get_map()["alt_error"] = bool_message::create(altError);

			try {
			response->get_map()["radar"] = object_message::create();
			response->get_map()["radar"]->get_map()["lat"] = double_message::create(ApiHelper::SafeDouble(rt.GetPosition().GetPosition().m_Latitude));
			response->get_map()["radar"]->get_map()["lon"] = double_message::create(ApiHelper::SafeDouble(rt.GetPosition().GetPosition().m_Longitude));
			} catch (...) {}
		}

		// Coordination
		response->get_map()["coordination"] = object_message::create();
		response->get_map()["coordination"]->get_map()["enter_alt_value"] = int_message::create(fp.GetEntryCoordinationAltitude());
		response->get_map()["coordination"]->get_map()["enter_alt_state"] = int_message::create(fp.GetEntryCoordinationAltitudeState());
		response->get_map()["coordination"]->get_map()["enter_point"] = ApiHelper::SafeStringMessage(fp.GetEntryCoordinationPointName());
		response->get_map()["coordination"]->get_map()["enter_point_state"] = int_message::create(fp.GetEntryCoordinationPointState());
		response->get_map()["coordination"]->get_map()["exit_alt_value"] = int_message::create(fp.GetExitCoordinationAltitude());
		response->get_map()["coordination"]->get_map()["exit_alt_state"] = int_message::create(fp.GetExitCoordinationAltitudeState());
		response->get_map()["coordination"]->get_map()["exit_point"] = ApiHelper::SafeStringMessage(fp.GetExitCoordinationPointName());
		response->get_map()["coordination"]->get_map()["exit_point_state"] = int_message::create(fp.GetExitCoordinationNameState());
		response->get_map()["coordination"]->get_map()["next_controller_state"] = int_message::create(fp.GetCoordinatedNextControllerState());

		// Controller Assigned Data
		std::string excdsGroundStatus = "";

		const std::string groundStatus = ApiHelper::SafeString(fp.GetGroundState());
		bool cleared = fp.GetClearenceFlag();
		const std::string scratchPad = ApiHelper::SafeString(fp.GetControllerAssignedData().GetScratchPadString());
		if (scratchPad == "RREL " || scratchPad == "RREL")
			excdsGroundStatus = "TXRL";
		else if (scratchPad == "RREQ " || scratchPad == "RREQ")
			excdsGroundStatus = "TXRQ";
		else if (groundStatus == "ARR")
			excdsGroundStatus = "ARR";
		else if (groundStatus == "TXIN")
			excdsGroundStatus = "TXIN";
		else if (groundStatus == "PARK")
			excdsGroundStatus = "PARK";
		else if (groundStatus == "TAXI")
			excdsGroundStatus = "TAXI";
		else if (groundStatus == "PUSH")
			excdsGroundStatus = "PUSH";
		else
		{
			if (cleared)
			{
				if (groundStatus == "DEPA")
					excdsGroundStatus = "DEPA";
				else
					excdsGroundStatus = "CLEA";
			}
			else
			{
				excdsGroundStatus = "NSTS";
			}
		}

		// Special Status
		// T = Text
		// M = Medevac
		// R = Recieve only
		// ? = Unknown voice capability

		std::string excdsStatus;
		const std::string remarks = ApiHelper::SafeString(fp.GetFlightPlanData().GetRemarks());
		char commType = std::toupper(fp.GetControllerAssignedData().GetCommunicationType());

		if (commType == 'T')
			excdsStatus = "T";
		else if (remarks.find("STS/MEDEVAC") != std::string::npos)
			excdsStatus = "M";
		else if (commType == 'R')
			excdsStatus = "R";
		else if (commType == '?')
			excdsStatus = "?";
		else
			excdsStatus = "";

		int fpstate = fp.GetState();

		response->get_map()["controllerData"] = object_message::create();
		response->get_map()["controllerData"]->get_map()["heading"] = int_message::create(fp.GetControllerAssignedData().GetAssignedHeading());
		response->get_map()["controllerData"]->get_map()["ground_status"] = string_message::create(excdsGroundStatus);
		response->get_map()["controllerData"]->get_map()["scratchpad"] = string_message::create(scratchPad);
		response->get_map()["controllerData"]->get_map()["special_status"] = string_message::create(excdsStatus);
		response->get_map()["controllerData"]->get_map()["fp_tracking_state"] = int_message::create(fp.GetFPState());
		response->get_map()["controllerData"]->get_map()["squawk"] = ApiHelper::SafeStringMessage(fp.GetControllerAssignedData().GetSquawk());
		response->get_map()["controllerData"]->get_map()["controller_tracking_state"] = int_message::create(fpstate);

		try {
			// Position ID is authoritative even when the controller object is offline /
			// not in the local controller list (ControllerSelectByPositionId fails).
			const std::string trackingCjs = ApiHelper::SafeString(fp.GetTrackingControllerId());
			response->get_map()["controllerData"]->get_map()["tracking_controller"] =
				string_message::create(trackingCjs);

			EuroScopePlugIn::CController nextController = bridgeInstance->ControllerSelect(fp.GetCoordinatedNextController());
			std::string nextCtrlr = "";
			if (nextController.IsValid()) nextCtrlr = ApiHelper::SafeString(nextController.GetPositionId());
			response->get_map()["controllerData"]->get_map()["next_controller"] = string_message::create(nextCtrlr);
			response->get_map()["controllerData"]->get_map()["handoff_controller"] =
				string_message::create(ApiHelper::SafeString(fp.GetHandoffTargetControllerId()));

			double frequency = 199.998;
			if (!trackingCjs.empty()) {
				EuroScopePlugIn::CController trackingController =
					bridgeInstance->ControllerSelectByPositionId(trackingCjs.c_str());
				if (trackingController.IsValid())
					frequency = trackingController.GetPrimaryFrequency();
			}
			response->get_map()["controllerData"]->get_map()["freq"] = double_message::create(ApiHelper::SafeDouble(frequency));
		}
		catch (...) {
			OutputDebugString("EXCDS error getting controller data");
		}

		// Flight Plan Data
		response->get_map()["fpdata"] = object_message::create();
		response->get_map()["fpdata"]->get_map()["alerting"] = bool_message::create(fp.GetClearenceFlag());
		response->get_map()["fpdata"]->get_map()["ifr"] = bool_message::create(
			ApiHelper::SafeString(fp.GetFlightPlanData().GetPlanType()) == "I"
		);
		response->get_map()["fpdata"]->get_map()["remarks"] = string_message::create(remarks);
		response->get_map()["fpdata"]->get_map()["alternate"] =
			ApiHelper::SafeStringMessage(fp.GetFlightPlanData().GetAlternate());

		// FP Track
		response->get_map()["fp_track"] = object_message::create();

		bool isValid = fp.GetFPState() == 1 && !fp.GetCorrelatedRadarTarget().IsValid() && fp.GetFPTrackPosition().IsValid();
		response->get_map()["fp_track"]->get_map()["is_valid"] = bool_message::create(isValid);

		if (isValid) {
			response->get_map()["fp_track"]->get_map()["lat"] = double_message::create(
				ApiHelper::SafeDouble(fp.GetFPTrackPosition().GetPosition().m_Latitude)
			);
			response->get_map()["fp_track"]->get_map()["long"] = double_message::create(
				ApiHelper::SafeDouble(fp.GetFPTrackPosition().GetPosition().m_Longitude)
			);
			response->get_map()["fp_track"]->get_map()["track"] = double_message::create(
				ApiHelper::SafeDouble(fp.GetFPTrackPosition().GetReportedHeadingTrueNorth())
			);
		}

		// Route Information
		const std::string dep = ApiHelper::SafeString(fp.GetFlightPlanData().GetOrigin());
		const std::string depRwy = ApiHelper::SafeString(fp.GetFlightPlanData().GetDepartureRwy());
		const std::string sid = ApiHelper::SafeString(fp.GetFlightPlanData().GetSidName());

		const std::string dest = ApiHelper::SafeString(fp.GetFlightPlanData().GetDestination());
		const std::string arrRwy = ApiHelper::SafeString(fp.GetFlightPlanData().GetArrivalRwy());
		const std::string star = ApiHelper::SafeString(fp.GetFlightPlanData().GetStarName());

		const std::string route = ApiHelper::SafeString(fp.GetFlightPlanData().GetRoute());
		const int routePoints = fp.GetExtractedRoute().GetPointsNumber();
		const bool hasExtractedRoute = routePoints >= 2;

		response->get_map()["route"] = object_message::create();
		response->get_map()["route"]->get_map()["departure"] = object_message::create();
		response->get_map()["route"]->get_map()["destination"] = object_message::create();

		response->get_map()["route"]->get_map()["departure"]->get_map()["code"] = string_message::create(dep);
		response->get_map()["route"]->get_map()["departure"]->get_map()["rwy"] = string_message::create(depRwy);
		response->get_map()["route"]->get_map()["departure"]->get_map()["procedure"] = string_message::create(sid);
		response->get_map()["route"]->get_map()["departure"]->get_map()["distance"] = double_message::create(ApiHelper::SafeDouble(fp.GetDistanceFromOrigin()));
		response->get_map()["route"]->get_map()["destination"]->get_map()["code"] = string_message::create(dest);
		response->get_map()["route"]->get_map()["destination"]->get_map()["rwy"] = string_message::create(arrRwy);
		response->get_map()["route"]->get_map()["destination"]->get_map()["procedure"] = string_message::create(star);
		response->get_map()["route"]->get_map()["destination"]->get_map()["distance"] = double_message::create(ApiHelper::SafeDouble(fp.GetDistanceToDestination()));
		response->get_map()["route"]->get_map()["text"] = string_message::create(route);

		// Sector timing / points only on full sweeps and explicit requests (full=true).
		if (full && hasExtractedRoute) {
			EuroScopePlugIn::CPosition origin = fp.GetExtractedRoute().GetPointPosition(0);
			EuroScopePlugIn::CPosition destination = fp.GetExtractedRoute().GetPointPosition(routePoints - 1);

			boolean eastbound = true;
			if (origin.DirectionTo(destination) > 179)
				eastbound = false;

			const std::string first = routePoints > 1
				? ApiHelper::SafeString(fp.GetExtractedRoute().GetPointName(1))
				: "";

			int sectorEntryTime = fp.GetSectorEntryMinutes();
			int sectorExitTime = fp.GetSectorExitMinutes();

			EuroScopePlugIn::CPosition sectorExit = fp.GetPositionPredictions().GetPosition(sectorEntryTime);
			response->get_map()["route"]->get_map()["eastbound"] = bool_message::create(eastbound);
			response->get_map()["route"]->get_map()["first_fix"] = string_message::create(first);
			response->get_map()["route"]->get_map()["track"] = int_message::create(origin.DirectionTo(destination));
			response->get_map()["route"]->get_map()["sector_exit_lat"] = double_message::create(ApiHelper::SafeDouble(sectorExit.m_Latitude));
			response->get_map()["route"]->get_map()["sector_exit_lon"] = double_message::create(ApiHelper::SafeDouble(sectorExit.m_Longitude));
			response->get_map()["route"]->get_map()["sector_entry_time"] = int_message::create(sectorEntryTime);
			response->get_map()["route"]->get_map()["sector_exit_time"] = int_message::create(sectorExitTime);
		}

        // Speeds
        std::string speed;
        int assignedMach = fp.GetControllerAssignedData().GetAssignedMach();
        int assignedSpeed = fp.GetControllerAssignedData().GetAssignedSpeed();

		response->get_map()["speeds"] = object_message::create();
		response->get_map()["speeds"]->get_map()["abbr"] = int_message::create(fp.GetFlightPlanData().GetTrueAirspeed());
		response->get_map()["speeds"]->get_map()["assigned_mach"] = int_message::create(assignedMach);
		response->get_map()["speeds"]->get_map()["assigned_speed"] = int_message::create(assignedSpeed);

		// Times
		const std::string enrouteHours = ApiHelper::SafeString(fp.GetFlightPlanData().GetEnrouteHours());
		const std::string enrouteMinutes = ApiHelper::SafeString(fp.GetFlightPlanData().GetEnrouteMinutes());

		response->get_map()["times"] = object_message::create();
		response->get_map()["times"]->get_map()["actual"] = ApiHelper::SafeStringMessage(fp.GetFlightPlanData().GetActualDepartureTime());
		response->get_map()["times"]->get_map()["enroute_mins"] = string_message::create(enrouteMinutes);
		response->get_map()["times"]->get_map()["enroute_hours"] = string_message::create(enrouteHours);
		response->get_map()["times"]->get_map()["departure"] = ApiHelper::SafeStringMessage(fp.GetFlightPlanData().GetEstimatedDepartureTime());
		response->get_map()["times"]->get_map()["ete"] = int_message::create(fp.GetPositionPredictions().GetPointsNumber());

		response->get_map()["success"] = bool_message::create(true);

		if (fp.GetCorrelatedRadarTarget().IsValid()) {
			response->get_map()["target_id"] = ApiHelper::SafeStringMessage(fp.GetCorrelatedRadarTarget().GetSystemID());
		}

		response->get_map()["estimates"] = object_message::create();

		// EXCDs estimate
		const std::string arrivalEstimateName = dest;
		const int arrivalEstimateTime = fp.GetPositionPredictions().GetPointsNumber() - 1;

		response->get_map()["estimates"]->get_map()["arrival_time"] = int_message::create(arrivalEstimateTime);
		response->get_map()["estimates"]->get_map()["arrival_fix"] = string_message::create(arrivalEstimateName);

		if (full && routePoints > 0)
		{
			sio::message::ptr pointsMessage = sio::array_message::create();

			for (int i = 0; i < routePoints; i++) {
				sio::message::ptr msg = sio::object_message::create();

				EuroScopePlugIn::CPosition pos = fp.GetExtractedRoute().GetPointPosition(i);
				msg->get_map()["lat"] = double_message::create(ApiHelper::SafeDouble(pos.m_Latitude));
				msg->get_map()["long"] = double_message::create(ApiHelper::SafeDouble(pos.m_Longitude));
				msg->get_map()["eta"] = double_message::create(ApiHelper::SafeDouble(fp.GetExtractedRoute().GetPointDistanceInMinutes(i)));
				msg->get_map()["name"] = ApiHelper::SafeStringMessage(fp.GetExtractedRoute().GetPointName(i));

				pointsMessage->get_vector().push_back(msg);
			}

			response->get_map()["points"] = pointsMessage;
		}

		return true;
	}
	catch (const std::exception& e) {
		PluginSentry::CaptureMessage(std::string("FP serialize failed: ") + e.what());
		return markFailure(e.what());
	}
	catch (...) {
		PluginSentry::CaptureMessage("FP_SERIALIZE_FAILED");
		return markFailure("FP_SERIALIZE_FAILED");
	}
}

#pragma endregion

/**
* ---------------------------
* Internal methods
*
* Methods only used for this class!
* ---------------------------
*/

/*
* This is used to check if a callsign has a flight plan to modify, and we (the controller) are able to modify it.
* Returns true if the flight plan is valid.
*/
bool MessageHandler::FlightPlanChecks(EuroScopePlugIn::CFlightPlan fp, message::ptr response, sio::event& e)
{
	//#if _DEBUG
	//	CEXCDSBridge::GetInstance()->DisplayUserMessage("EXCDS Bridge [DEBUG]", "Msg Recieve", e.get_message()->get_map()["message"]->get_string().c_str(), true, true, true, true, true);
	//#endif

	try {
		// Does the flight plan exist?
		if (!fp.IsValid())
		{
			AckNotModifiedAndReject(e, response, "Flight plan not found.");
			CEXCDSBridge::SendEuroscopeMessage(response->get_map()["callsign"]->get_string().c_str(), "Cannot modify.", "NO_FPLN");
			return false;
		}

		// Are we allowed to modify this aircraft?
		if (!fp.GetTrackingControllerIsMe() && strlen(fp.GetTrackingControllerId()) != 0)
		{
			AckNotModifiedAndReject(e, response, "Aircraft is being tracked by another controller.");
			CEXCDSBridge::SendEuroscopeMessage(response->get_map()["callsign"]->get_string().c_str(), "Cannot modify.", "ALREADY_TRACKED");
			return false;
		}

		return true;
	}
	catch (...)
	{
		return false;
	}
}

/*
* Tell the websocket the aircraft was not modified.
*/
message::ptr MessageHandler::NotModified(message::ptr response, std::string reason)
{
	response->get_map()["modified"] = bool_message::create(false);
	response->get_map()["reason"] = string_message::create(reason);

	return response;
}

void MessageHandler::EmitBridgeCommandRejected(sio::event& e, const std::string& reason)
{
	message::ptr logPayload = object_message::create();
	std::string callsign;
	try {
		callsign = e.get_message()->get_map()["callsign"]->get_string();
	}
	catch (...) {
		callsign = "";
	}
	logPayload->get_map()["callsign"] = string_message::create(callsign);
	logPayload->get_map()["event"] = string_message::create(e.get_name());
	logPayload->get_map()["message"] = string_message::create(reason);
	CEXCDSBridge::EmitSafe("BRIDGE_COMMAND_REJECTED", logPayload);
}

void MessageHandler::AckNotModifiedAndReject(sio::event& e, message::ptr response, const std::string& reason)
{
	e.put_ack_message(NotModified(response, reason));
	EmitBridgeCommandRejected(e, reason);
}

/*
* Adds the specified runway to the incoming route, depending on if it is departing or arriving.
*
* This is so EuroScope can interpret the runway change properly.
*/
std::string MessageHandler::AddRunwayToRoute(std::string runway, EuroScopePlugIn::CFlightPlan fp, bool departure)
{
	std::string route = fp.GetFlightPlanData().GetRoute();
#if _DEBUG
	CEXCDSBridge::GetInstance()->DisplayUserMessage("EXCDS Bridge [DEBUG]", std::string("ROUTE (" + std::string(fp.GetCallsign()) + ")").c_str(), route.c_str(), true, true, true, true, true);
#endif

	// Store the SID or STAR depending on what we are looking for.
	std::string procedure = departure ? fp.GetFlightPlanData().GetSidName() : fp.GetFlightPlanData().GetStarName();
	std::string airport = departure ? fp.GetFlightPlanData().GetOrigin() : fp.GetFlightPlanData().GetDestination();

	/*
	* Euroscope uses the format "{PROCEDURE}/{RUNWAY}" when determining runway assignments. If there is no procedure,
	* the format "{AIRPORT}/{RUNWAY}" is used.
	*/
	std::string runwayAssignment;
	if (procedure != "")
	{
		// There should always be a procedure. `.GetStarName()` and `.GetSidName()` always return one if it is in the flight plan,
		// and registered in the sector file.

		// Regex replaces the current procedure name, and any runway with it.
		// If the procedure is not found, it will proceed to the bottom of this method.
		runwayAssignment = procedure + "/" + runway;
		if (route.find(procedure) != std::string::npos)
		{
			route = regex_replace(route, std::regex("(" + procedure + "|" + airport + ")" + "/?[0-3]?[0-9]?"), runwayAssignment);

#if _DEBUG
			CEXCDSBridge::GetInstance()->DisplayUserMessage("EXCDS Bridge [DEBUG]", std::string("MOD ROUTE (" + std::string(fp.GetCallsign()) + ")").c_str(), route.c_str(), true, true, true, true, true);
#endif

			return route;
		}
	}
	else
	{
		runwayAssignment = airport + "/" + runway;

		// Is the airport already in the route string?
		if (route.find(airport) != std::string::npos)
		{
			// Regex will replace the current airport, and any runway already with it.
			route = regex_replace(route, std::regex("(" + airport + ")" + "/?[0-3]?[0-9]?"), runwayAssignment);

#if _DEBUG
			CEXCDSBridge::GetInstance()->DisplayUserMessage("EXCDS Bridge [DEBUG]", std::string("MOD ROUTE (" + std::string(fp.GetCallsign()) + ")").c_str(), route.c_str(), true, true, true, true, true);
#endif

			return route;
		}
	}

	// Add the new runway assignment to the route as it isn't there already
	if (departure)
	{
		route = runwayAssignment + " " + route;
	}
	else
	{
		route += " " + runwayAssignment;
	}

#if _DEBUG
	CEXCDSBridge::GetInstance()->DisplayUserMessage("EXCDS Bridge [DEBUG]", std::string("MOD ROUTE (" + std::string(fp.GetCallsign()) + ")").c_str(), route.c_str(), true, true, true, true, true);
#endif

	return route;
}

void MessageHandler::DirectTo(std::string waypoint, EuroScopePlugIn::CFlightPlan fp, bool newRoute = false)
{
	try {
		if (!fp.IsValid()) return;

		fp.GetControllerAssignedData().SetDirectToPointName(waypoint.c_str());

		std::string presentPosition;
		float lat, lon, latmin, lonmin;
		double longitudedecmin = 0;
		double latitudedecmin = 0;
		bool hasPosition = false;

		if (fp.GetCorrelatedRadarTarget().IsValid())
		{
			double longitudedecmin = modf(fp.GetCorrelatedRadarTarget().GetPosition().GetPosition().m_Longitude, &lon);
			double latitudedecmin = modf(fp.GetCorrelatedRadarTarget().GetPosition().GetPosition().m_Latitude, &lat);
			hasPosition = true;
		}
		else if (fp.GetFPTrackPosition().IsValid())
		{
			double longitudedecmin = modf(fp.GetFPTrackPosition().GetPosition().m_Longitude, &lon);
			double latitudedecmin = modf(fp.GetFPTrackPosition().GetPosition().m_Latitude, &lat);
			hasPosition = true;
		}

		if (hasPosition)
		{
			latmin = abs(round(latitudedecmin * 60));
			lonmin = abs(round(longitudedecmin * 60));
			std::string lonString = std::to_string(static_cast<int>(abs(lon)));
			if (lonString.size() < 3)
			{
				lonString.insert(lonString.begin(), 3 - lonString.size(), '0');
			}

			std::string latSuffix = (lat > 0) ? "N" : "S";
			std::string lonSuffix = (lon > 0) ? "E" : "W";
			presentPosition = std::to_string(static_cast<int>(lat)) + std::to_string(static_cast<int>(latmin)) + latSuffix + lonString + std::to_string(static_cast<int>(lonmin)) + lonSuffix + " ";

			if (!newRoute)
			{
				std::string routeString = fp.GetFlightPlanData().GetRoute();
				auto itr = routeString.find(waypoint.c_str());
				if (itr != routeString.npos)
				{
					routeString = routeString.substr(itr);
					routeString.insert(0, presentPosition);
				}
				else
				{
					routeString = presentPosition;
					for (int i = fp.GetExtractedRoute().GetPointsAssignedIndex(); i < fp.GetExtractedRoute().GetPointsNumber(); i++) {
						std::string waypoint = fp.GetExtractedRoute().GetPointName(i);
						routeString += waypoint + " ";
					}
				}

				fp.GetFlightPlanData().SetRoute(routeString.c_str());
			}
			else
			{
				std::string newRouteString = presentPosition + waypoint.substr(4);
				fp.GetFlightPlanData().SetRoute(newRouteString.c_str());
			}
			fp.GetFlightPlanData().AmendFlightPlan();
		}
	}
	catch (...) {}

}

bool MessageHandler::StatusAssign(std::string status, EuroScopePlugIn::CFlightPlan fp, std::string departureTime = "")
{
	try {
		// ------------------ EXCDs Aircraft Status ----------------
	// NSTS = No status, not updated
	// ABNC = Airborne no IFR
	// CLRD = Tower has issued an IFR clearance
	// PUSH = Aircraft has been authorized to pushback (if required)
	// TXOC = Tower has taxied the aircraft
	// TXRQ = Taxiing aircraft awaiting IFR release // clearance
	// TXRL = Taxiing aircraft with valid ifr release
	// DEPA = Airborne
	// ARR = Within 30nm of arrival airport
	// TXIN = Taxiing in
	// PARK = Flight plan is closed
	//
	// Status is commanded via temporary scratchpad writes. Restore the prior
	// scratchpad afterward so IWP taxi CLX / SFI is not left as CLEA/TAXI/etc.
	// DEPA intentionally clears scratchpad instead of restoring.

		bool success = false;
		const std::string previousScratchpad = ApiHelper::SafeString(
			fp.GetControllerAssignedData().GetScratchPadString());
		bool restoreScratchpad = true;

		if (strcmp(status.c_str(), "NSTS") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("NSTS");
			success = fp.GetControllerAssignedData().SetScratchPadString("NOTC");
		}
		else if (strcmp(status.c_str(), "CLRD") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("CLEA");
		}
		else if (strcmp(status.c_str(), "PUSH") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("PUSH");
		}
		else if (strcmp(status.c_str(), "TXOC") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("CLEA");
			success = fp.GetControllerAssignedData().SetScratchPadString("TAXI");
		}
		else if (strcmp(status.c_str(), "TXRQ") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("TAXI");
			success = fp.GetControllerAssignedData().SetScratchPadString("RREQ ");
		}
		else if (strcmp(status.c_str(), "TXRL") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("TAXI");
			success = fp.GetControllerAssignedData().SetScratchPadString("CLEA");

			OutputDebugString("TXRL");

			// 1 = FSS / 5 = APP/DEP / 6 = CTR
			if (CEXCDSBridge::GetInstance()->ControllerMyself().GetFacility() > 1 && CEXCDSBridge::GetInstance()->ControllerMyself().GetFacility() < 5)
			{
				fp.GetControllerAssignedData().SetScratchPadString(previousScratchpad.c_str());
				return false;
			}

			success = fp.GetControllerAssignedData().SetScratchPadString("RREL ");
		}
		else if (strcmp(status.c_str(), "DEPA") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("DEPA");
			success = fp.GetControllerAssignedData().SetScratchPadString("CLEA");

			std::string recDepartureTime = fp.GetFlightPlanData().GetActualDepartureTime();

			if (departureTime.length() == 4)
				success = fp.GetFlightPlanData().SetActualDepartureTime(departureTime.c_str());
			else if (recDepartureTime.length() == 4)
				success = fp.GetFlightPlanData().SetActualDepartureTime(recDepartureTime.c_str());
			else
				fp.GetFlightPlanData().SetActualDepartureTime(fp.GetFlightPlanData().GetActualDepartureTime());

			restoreScratchpad = false;
			fp.GetControllerAssignedData().SetScratchPadString("");
		}
		else if (strcmp(status.c_str(), "ARR") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("ARR");
		}
		else if (strcmp(status.c_str(), "TXIN") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("TXIN");
		}
		else if (strcmp(status.c_str(), "PARK") == 0)
		{
			success = fp.GetControllerAssignedData().SetScratchPadString("PARK");
		}
		else
		{
			success = false;
			restoreScratchpad = false;
		}

		if (restoreScratchpad)
		{
			fp.GetControllerAssignedData().SetScratchPadString(previousScratchpad.c_str());
		}

		return success;
	}
	catch (...) {
		return false;
	}
}

int nextAvail = 1;
std::string MessageHandler::SquawkGenerator(std::string squawkPrefix)
{
	try {
		std::unordered_set<std::string> assignedSquawks = {
			"1201", "1202", "1234", "1255", "1277", "4453"
		};

		// First, collect all assigned squawk codes
		for (
			EuroScopePlugIn::CFlightPlan fp = CEXCDSBridge::GetInstance()->FlightPlanSelectFirst();
			fp.IsValid();
			fp = CEXCDSBridge::GetInstance()->FlightPlanSelectNext(fp)
			) {
			assignedSquawks.insert(fp.GetControllerAssignedData().GetSquawk());
		}

		bool wasReset = false;
		int start = nextAvail;
		if (start > 78) start = 1; // Reset to 001 if we exceed 7777

		// Now, generate and check for an available squawk code
		for (int i = nextAvail; i <= 78; i++) {
			if (i == 78) {
				if (wasReset) {
					return "";
				}

				i = 0;
				wasReset = true;
				continue;
			}
			
			if (i % 10 > 7) continue;

			std::string squawkSuffix = std::to_string(i);
			squawkSuffix.insert(squawkSuffix.begin(), 2 - squawkSuffix.length(), '0'); // Pad to 2 digits
			std::string transponder = squawkPrefix + squawkSuffix;

			if (assignedSquawks.find(transponder) == assignedSquawks.end()) {
				nextAvail = i + 1;
				return transponder;
			}
		}

		return "";
	}
	catch (...) {
		return "";
	}
}
