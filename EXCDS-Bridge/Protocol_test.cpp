/**
 * Standalone protocol fixture / inventory runner.
 * Build (from EXCDS-Bridge folder):
 *   cl /nologo /EHsc /std:c++17 /I. /I EXCDS-Bridge /I protocol /I socket.io-client-cpp\src EXCDS-Bridge\Protocol_test.cpp /Fe:Protocol_test.exe
 */

#include "BridgeProtocol.h"
#include "MessageFields.h"
#include "MessageHelpers.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void Expect(bool cond, const std::string& msg)
{
	if (!cond) {
		std::cerr << "FAIL: " << msg << "\n";
		++gFailures;
	}
	else {
		std::cout << "ok: " << msg << "\n";
	}
}

std::string ReadFile(const std::string& path)
{
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		throw std::runtime_error("Unable to read " + path);
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::string Trim(const std::string& value)
{
	size_t start = 0;
	while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
		++start;
	}
	size_t end = value.size();
	while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
		--end;
	}
	return value.substr(start, end - start);
}

std::map<std::string, std::string> ParseFlatObject(const std::string& json)
{
	std::map<std::string, std::string> out;
	const std::regex field("\"([^\"]+)\"\\s*:\\s*(\"[^\"]*\"|-?[0-9]+|true|false)");
	for (std::sregex_iterator it(json.begin(), json.end(), field), end; it != end; ++it) {
		std::string value = (*it)[2];
		if (!value.empty() && value.front() == '"') {
			value = value.substr(1, value.size() - 2);
		}
		out[(*it)[1]] = value;
	}
	return out;
}

std::string ExtractObject(const std::string& json, const std::string& key)
{
	const std::string needle = "\"" + key + "\"";
	const auto keyPos = json.find(needle);
	if (keyPos == std::string::npos) {
		throw std::runtime_error("Missing fixture key " + key);
	}
	const auto brace = json.find('{', keyPos);
	if (brace == std::string::npos) {
		throw std::runtime_error("Fixture " + key + " is not an object");
	}
	int depth = 0;
	for (size_t i = brace; i < json.size(); ++i) {
		if (json[i] == '{') ++depth;
		if (json[i] == '}') {
			--depth;
			if (depth == 0) {
				return json.substr(brace, i - brace + 1);
			}
		}
	}
	throw std::runtime_error("Unterminated fixture object " + key);
}

sio::message::ptr ToSioObject(const std::map<std::string, std::string>& fields)
{
	sio::message::ptr msg = sio::object_message::create();
	for (const auto& [key, value] : fields) {
		bool numeric = !value.empty() && (std::isdigit(static_cast<unsigned char>(value[0])) || value[0] == '-');
		if (numeric) {
			msg->get_map()[key] = sio::int_message::create(std::stoll(value));
		}
		else {
			msg->get_map()[key] = sio::string_message::create(value);
		}
	}
	return msg;
}

bool AllowedRaw(const std::string& value)
{
	return IsAllowedRawEuroScopeMessage(value);
}

const char* kCommands[] = {
	BridgeProtocol::UPDATE_ALTITUDE,
	BridgeProtocol::UPDATE_SCRATCHPAD,
	BridgeProtocol::UPDATE_STATUS,
	BridgeProtocol::UPDATE_TRACKING_STATUS,
	BridgeProtocol::UPDATE_SPEED,
	BridgeProtocol::UPDATE_TIME,
	BridgeProtocol::UPDATE_DEPARTURE_TIME,
	BridgeProtocol::UPDATE_DIRECT,
	BridgeProtocol::UPDATE_ROUTE,
	BridgeProtocol::UPDATE_FLIGHT_PLAN,
	BridgeProtocol::UPDATE_SQUAWK,
	BridgeProtocol::UPDATE_ANNOTATION,
	BridgeProtocol::SYNC_ANNOTATIONS,
	BridgeProtocol::UPDATE_AIRCRAFT_STATE,
	BridgeProtocol::UPDATE_COMM_TYPE,
	BridgeProtocol::NEW_FLIGHT_PLAN,
	BridgeProtocol::UPDATE_POSITIONS,
	BridgeProtocol::HANDOFF_TARGET,
	BridgeProtocol::ACCEPT_HANDOFF,
	BridgeProtocol::REFUSE_HANDOFF,
	BridgeProtocol::ACCEPT_COORD,
	BridgeProtocol::REFUSE_COORD,
	BridgeProtocol::INITIATE_COORDINATION,
	BridgeProtocol::CORRELATE_TARGET,
	BridgeProtocol::DECORRELATE_TARGET,
	BridgeProtocol::PUSH_FLIGHT_STRIP,
	BridgeProtocol::SEND_PDC,
	BridgeProtocol::SEND_FREQ_MESSAGE,
	BridgeProtocol::SEND_RAW_MESSAGE,
	BridgeProtocol::REQUEST_ALL_FP_DATA,
	BridgeProtocol::REQUEST_FP_DATA_CALLSIGN,
	BridgeProtocol::REQUEST_FP_DATA_DESTINATION,
};

std::vector<std::string> RequiredKeys(const std::string& eventsJson, const std::string& command)
{
	const auto pos = eventsJson.find("\"id\": \"" + command + "\"");
	if (pos == std::string::npos) {
		throw std::runtime_error("bridge-events.json missing " + command);
	}
	const auto req = eventsJson.find("\"required\"", pos);
	const auto open = eventsJson.find('[', req);
	const auto close = eventsJson.find(']', open);
	const std::string body = eventsJson.substr(open + 1, close - open - 1);
	std::vector<std::string> keys;
	const std::regex keyRe("\"([^\"]+)\"");
	for (std::sregex_iterator it(body.begin(), body.end(), keyRe), end; it != end; ++it) {
		keys.push_back((*it)[1]);
	}
	return keys;
}

} // namespace

int main()
{
	Expect(std::string(BridgeProtocol::PLUGIN_VERSION) == "2.5.1", "plugin version is 2.5.1");
	Expect(std::string(BridgeProtocol::PROTOCOL_VERSION) == "1.0.0", "protocol version is 1.0.0");

	const std::string bindSource = ReadFile("EXCDS-Bridge/CEXCDSBridge.cpp");
	for (const char* command : kCommands) {
		const std::string token = std::string("BridgeProtocol::") + command;
		Expect(bindSource.find(token) != std::string::npos, std::string(command) + " is bound");
	}

	const std::string fixtures = ReadFile("protocol/fixtures/bridge.json");
	const std::string events = ReadFile("protocol/bridge-events.json");
	const std::string acceptBlock = fixtures.substr(fixtures.find("\"accept\""), fixtures.find("\"reject\"") - fixtures.find("\"accept\""));
	const std::string rejectBlock = fixtures.substr(fixtures.find("\"reject\""));

	{
		const auto payload = ToSioObject(ParseFlatObject(ExtractObject(acceptBlock, "UPDATE_ALTITUDE")));
		Expect(RequireObjectString(payload, "callsign") == "ACA123", "accept UPDATE_ALTITUDE callsign");
	}
	{
		const auto payload = ToSioObject(ParseFlatObject(ExtractObject(acceptBlock, "SEND_RAW_MESSAGE")));
		const std::string value = RequireObjectString(payload, "value");
		Expect(AllowedRaw(value), "accept SEND_RAW_MESSAGE allowlist");
	}
	{
		const auto payload = ToSioObject(ParseFlatObject(ExtractObject(acceptBlock, "REQUEST_ALL_FP_DATA")));
		Expect(payload->get_map().find("id") != payload->get_map().end(), "accept REQUEST_ALL_FP_DATA");
	}

	{
		bool threw = false;
		try {
			const auto payload = ToSioObject(ParseFlatObject(ExtractObject(rejectBlock, "UPDATE_ALTITUDE")));
			RequireObjectString(payload, "callsign");
		}
		catch (const std::exception&) {
			threw = true;
		}
		Expect(threw, "reject UPDATE_ALTITUDE missing callsign");
	}
	{
		const auto payload = ToSioObject(ParseFlatObject(ExtractObject(rejectBlock, "SEND_RAW_MESSAGE")));
		Expect(!AllowedRaw(RequireObjectString(payload, "value")), "reject SEND_RAW_MESSAGE .quit");
	}

	for (const char* command : kCommands) {
		const auto required = RequiredKeys(events, command);
		Expect(events.find(std::string("\"id\": \"") + command + "\"") != std::string::npos,
			std::string(command) + " listed in bridge-events.json");
		if (std::string(command) != "REQUEST_ALL_FP_DATA" &&
			std::string(command) != "REQUEST_FP_DATA_DESTINATION" &&
			std::string(command) != "SEND_RAW_MESSAGE") {
			Expect(!required.empty() && required[0] == "callsign",
				std::string(command) + " requires callsign");
		}
	}

	if (gFailures) {
		std::cerr << gFailures << " failure(s)\n";
		return 1;
	}
	std::cout << "all tests passed\n";
	return 0;
}
