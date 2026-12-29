#include "InfParser.h"

#include <cctype>

namespace
{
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

	std::string ToUpper(std::string value)
	{
		for (char& ch : value) {
			ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
		}
		return value;
	}

	bool CallsignsEqual(const std::string& a, const std::string& b)
	{
		if (a.empty() || b.empty()) {
			return false;
		}
		return ToUpper(Trim(a)) == ToUpper(Trim(b));
	}

	size_t FindIgnoreCase(const std::string& haystack, const char* needle)
	{
		const std::string upperHay = ToUpper(haystack);
		const std::string upperNeedle = ToUpper(needle);
		return upperHay.find(upperNeedle);
	}

	std::string ReadDigitsAfter(const std::string& message, size_t start)
	{
		std::string digits;
		for (size_t i = start; i < message.size(); ++i) {
			const unsigned char ch = static_cast<unsigned char>(message[i]);
			if (!std::isdigit(ch)) {
				break;
			}
			digits.push_back(static_cast<char>(ch));
			if (digits.size() >= 12) {
				break;
			}
		}
		return digits;
	}

	std::string ReadTokenAfter(const std::string& message, size_t start)
	{
		size_t i = start;
		while (i < message.size() && std::isspace(static_cast<unsigned char>(message[i]))) {
			++i;
		}
		size_t end = i;
		while (end < message.size() && !std::isspace(static_cast<unsigned char>(message[end]))) {
			++end;
		}
		return message.substr(i, end - i);
	}

	InfPlugin ParsePluginEntry(const std::string& raw)
	{
		InfPlugin plugin;
		const std::string entry = Trim(raw);
		if (entry.empty()) {
			return plugin;
		}

		const size_t slash = entry.rfind('/');
		if (slash == std::string::npos || slash == 0 || slash + 1 >= entry.size()) {
			plugin.name = entry;
			return plugin;
		}

		plugin.name = Trim(entry.substr(0, slash));
		plugin.version = Trim(entry.substr(slash + 1));
		return plugin;
	}
}

ParsedInf InfParser::Parse(const std::string& message)
{
	ParsedInf parsed;
	const size_t pidPos = FindIgnoreCase(message, "PID=");
	if (pidPos == std::string::npos) {
		return parsed;
	}

	parsed.cid = ReadDigitsAfter(message, pidPos + 4);
	if (parsed.cid.empty()) {
		return parsed;
	}

	const size_t esPos = FindIgnoreCase(message, "EUROSCOPE ");
	if (esPos != std::string::npos) {
		parsed.euroscopeVersion = ReadTokenAfter(message, esPos + 10);
	}

	size_t searchFrom = 0;
	for (;;) {
		const size_t pluginPos = FindIgnoreCase(message.substr(searchFrom), "PLUG-IN:");
		if (pluginPos == std::string::npos) {
			break;
		}
		const size_t absolute = searchFrom + pluginPos;
		const size_t nameStart = absolute + 8;
		size_t next = FindIgnoreCase(message.substr(nameStart), "PLUG-IN:");
		const size_t nameEnd = next == std::string::npos ? message.size() : nameStart + next;
		InfPlugin plugin = ParsePluginEntry(message.substr(nameStart, nameEnd - nameStart));
		if (!plugin.name.empty()) {
			parsed.plugins.push_back(plugin);
		}
		searchFrom = nameEnd;
		if (searchFrom >= message.size()) {
			break;
		}
	}

	parsed.ok = true;
	return parsed;
}

bool InfParser::IsSelfInfReply(
	const std::string& senderCallsign,
	const std::string& receiverCallsign,
	const std::string& selfCallsign,
	const std::string& message)
{
	const ParsedInf parsed = Parse(message);
	if (!parsed.ok) {
		return false;
	}
	if (selfCallsign.empty()) {
		return false;
	}
	return CallsignsEqual(senderCallsign, selfCallsign) ||
		CallsignsEqual(receiverCallsign, selfCallsign);
}

bool InfParser::IsLiveVatsimConnection(int connectionType)
{
	// DIRECT, VIA_PROXY, SIMULATOR_CLIENT, SWEATBOX. Playback and simulator
	// server are not a live VATSIM login.
	return connectionType == 1 || connectionType == 2 || connectionType == 5 || connectionType == 6;
}
