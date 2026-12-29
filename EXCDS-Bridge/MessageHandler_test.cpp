/**
 * Standalone MessageHandler helper tests.
 * Build (from EXCDS-Bridge folder):
 *   cl /nologo /EHsc /std:c++17 /I. /I EXCDS-Bridge EXCDS-Bridge\MessageHandler_test.cpp /Fe:MessageHandler_test.exe
 */

#include "MessageHelpers.h"

#include <iostream>
#include <string>
#include <unordered_set>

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

} // namespace

int main()
{
	Expect(IsAllowedRawEuroScopeMessage(".wallop help"), ".wallop help is allowed");
	Expect(IsAllowedRawEuroScopeMessage(".wallop"), ".wallop alone is allowed");
	Expect(IsAllowedRawEuroScopeMessage("/msg help"), "/msg is allowed");
	Expect(IsAllowedRawEuroScopeMessage(".point ABC"), ".point ABC is allowed");
	Expect(IsAllowedRawEuroScopeMessage(".correlate 123 ACA123"), ".correlate is allowed");
	Expect(!IsAllowedRawEuroScopeMessage(".quit"), ".quit is rejected");
	Expect(!IsAllowedRawEuroScopeMessage(".wallop\x01help"), "control characters are rejected");
	Expect(!IsAllowedRawEuroScopeMessage(".point"), ".point without fix is rejected");

	Expect(
		AddRunwayToRouteString("23", "BOVEY5 TULEX", "BOVEY5", "CYYZ", true) ==
			"BOVEY5/23 TULEX",
		"departure SID gets runway");
	Expect(
		AddRunwayToRouteString("05", "TULEX CYYZ", "", "CYYZ", false) == "TULEX CYYZ/05",
		"arrival without STAR replaces airport");
	Expect(
		AddRunwayToRouteString("23", "TULEX LINNG", "BOVEY5", "CYYZ", true) ==
			"BOVEY5/23 TULEX LINNG",
		"missing procedure is prepended on departure");
	Expect(
		AddRunwayToRouteString("05", "TULEX LINNG", "BOVEY6", "CYYZ", false) ==
			"TULEX LINNG BOVEY6/05",
		"missing STAR is appended on arrival");

	std::unordered_set<std::string> assigned = {
		"1201", "1202", "1234", "1255", "1277", "4453"
	};
	int nextAvail = 1;
	Expect(NextAvailableSquawk("12", assigned, nextAvail) == "1203", "skips reserved 1201/1202");
	Expect(nextAvail == 4, "advances nextAvail after 1203");
	assigned.insert("1203");
	Expect(NextAvailableSquawk("12", assigned, nextAvail) == "1204", "skips newly assigned 1203");

	if (gFailures) {
		std::cerr << gFailures << " failure(s)\n";
		return 1;
	}
	std::cout << "all tests passed\n";
	return 0;
}
