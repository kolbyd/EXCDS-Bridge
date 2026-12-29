#pragma once

#include <string>
#include <vector>

struct InfPlugin
{
	std::string name;
	std::string version;
};

struct ParsedInf
{
	bool ok = false;
	std::string cid;
	std::string euroscopeVersion;
	std::vector<InfPlugin> plugins;
};

class InfParser
{
public:
	/** Parse an inbound INF private-message body (`PID=… EuroScope … plug-in: …`). */
	static ParsedInf Parse(const std::string& message);

	/**
	 * Accept a self-INF reply only when the sender is this station, or the
	 * receiver is this station (EuroScope .inf PM path). Unrelated PMs are rejected.
	 */
	static bool IsSelfInfReply(
		const std::string& senderCallsign,
		const std::string& receiverCallsign,
		const std::string& selfCallsign,
		const std::string& message);

	static bool IsLiveVatsimConnection(int connectionType);
};
