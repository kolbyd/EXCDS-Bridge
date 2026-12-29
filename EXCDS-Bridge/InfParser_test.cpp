/**
 * Standalone fixture runner for InfParser.
 * Build (from EXCDS-Bridge folder):
 *   cl /EHsc /std:c++17 /I. EXCDS-Bridge\InfParser.cpp EXCDS-Bridge\InfParser_test.cpp /Fe:InfParser_test.exe
 */

#include "InfParser.h"

#include <iostream>
#include <string>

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

void ExpectEq(const std::string& actual, const std::string& expected, const std::string& msg)
{
	Expect(actual == expected, msg + " (got \"" + actual + "\", expected \"" + expected + "\")");
}

} // namespace

int main()
{
	const std::string sample =
		"PID=1398752 EuroScope 3.2.11.0 IP=1.2.3.4 SYS_UID=ABC FSVER= LT=1 LO=1 AL=0 1398752 "
		"plug-in: VATCANSitu/0.5.12.3 plug-in: EXCDS Bridge/2.0.10 plug-in: vSMR/1.1.5-beta";

	{
		const ParsedInf parsed = InfParser::Parse(sample);
		Expect(parsed.ok, "parse sample INF");
		ExpectEq(parsed.cid, "1398752", "CID");
		ExpectEq(parsed.euroscopeVersion, "3.2.11.0", "EuroScope version");
		Expect(parsed.plugins.size() == 3, "three plugins");
		if (parsed.plugins.size() == 3) {
			ExpectEq(parsed.plugins[0].name, "VATCANSitu", "plugin 0 name");
			ExpectEq(parsed.plugins[0].version, "0.5.12.3", "plugin 0 version");
			ExpectEq(parsed.plugins[1].name, "EXCDS Bridge", "plugin with spaces");
			ExpectEq(parsed.plugins[1].version, "2.0.10", "plugin 1 version");
			ExpectEq(parsed.plugins[2].name, "vSMR", "plugin 2 name");
			ExpectEq(parsed.plugins[2].version, "1.1.5-beta", "version suffix");
		}
	}

	{
		const ParsedInf parsed = InfParser::Parse("hello from another controller");
		Expect(!parsed.ok, "reject unrelated PM body");
	}

	{
		const ParsedInf parsed = InfParser::Parse("PID=abc EuroScope 3.2");
		Expect(!parsed.ok, "reject non-numeric PID");
	}

	Expect(
		InfParser::IsSelfInfReply("CYYZ_TWR", "CYYZ_TWR", "CYYZ_TWR", sample),
		"accept sender matching self");
	Expect(
		InfParser::IsSelfInfReply("SERVER", "CYYZ_TWR", "CYYZ_TWR", sample),
		"accept receiver matching self");
	Expect(
		!InfParser::IsSelfInfReply("OTHER_CTR", "SOMEONE", "CYYZ_TWR", sample),
		"reject unrelated PMs");
	Expect(
		!InfParser::IsSelfInfReply("CYYZ_TWR", "CYYZ_TWR", "CYYZ_TWR", "contact me"),
		"reject PM without PID");

	Expect(InfParser::IsLiveVatsimConnection(1), "DIRECT is live");
	Expect(InfParser::IsLiveVatsimConnection(2), "VIA_PROXY is live");
	Expect(InfParser::IsLiveVatsimConnection(6), "SWEATBOX is live");
	Expect(InfParser::IsLiveVatsimConnection(5), "SIMULATOR_CLIENT is live");
	Expect(!InfParser::IsLiveVatsimConnection(0), "NO is not live");
	Expect(!InfParser::IsLiveVatsimConnection(4), "PLAYBACK is not live");
	Expect(!InfParser::IsLiveVatsimConnection(3), "SIMULATOR_SERVER is not live");

	if (gFailures) {
		std::cerr << gFailures << " failure(s)\n";
		return 1;
	}
	std::cout << "all tests passed\n";
	return 0;
}
