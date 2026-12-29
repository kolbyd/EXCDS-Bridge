#pragma once

#include <cctype>
#include <cstring>
#include <regex>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

inline std::string TrimCopy(const std::string& value)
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

inline bool IsPrintableAtcText(const std::string& value, size_t maxLen)
{
	if (value.empty() || value.size() > maxLen) return false;
	for (unsigned char c : value) {
		if (c < 0x20 || c > 0x7E) return false;
	}
	return true;
}

inline bool MatchesIgnoreCasePrefix(const std::string& value, const char* prefix)
{
	const size_t n = std::strlen(prefix);
	if (value.size() < n) return false;
	for (size_t i = 0; i < n; ++i) {
		if (std::tolower(static_cast<unsigned char>(value[i])) !=
			std::tolower(static_cast<unsigned char>(prefix[i]))) {
			return false;
		}
	}
	return true;
}

inline bool IsAllowedRawEuroScopeMessage(const std::string& raw)
{
	const std::string value = TrimCopy(raw);
	if (!IsPrintableAtcText(value, 187)) return false;

	if (MatchesIgnoreCasePrefix(value, ".wallop")) {
		if (value.size() == 7) return true;
		return std::isspace(static_cast<unsigned char>(value[7])) != 0;
	}
	if (value[0] == '/' && value.size() >= 2 && value.size() <= 181) {
		return true;
	}
	if (MatchesIgnoreCasePrefix(value, ".point")) {
		const std::string rest = TrimCopy(value.substr(6));
		if (rest.empty() || rest.size() > 16) return false;
		for (unsigned char c : rest) {
			if (!(std::isalnum(c) || c == '_' || c == '/' || c == '-')) return false;
		}
		return value.size() > 6 && std::isspace(static_cast<unsigned char>(value[6])) != 0;
	}
	if (MatchesIgnoreCasePrefix(value, ".correlate")) {
		if (value.size() <= 10 || !std::isspace(static_cast<unsigned char>(value[10]))) {
			return false;
		}
		std::istringstream in(value.substr(11));
		std::string first;
		std::string second;
		std::string extra;
		if (!(in >> first >> second) || (in >> extra)) return false;
		if (second.size() < 2 || second.size() > 16) return false;
		for (unsigned char c : second) {
			if (!std::isalnum(c)) return false;
		}
		return true;
	}
	return false;
}

inline std::string AddRunwayToRouteString(
	const std::string& runway,
	std::string route,
	const std::string& procedure,
	const std::string& airport,
	bool departure)
{
	std::string runwayAssignment;
	if (procedure != "") {
		runwayAssignment = procedure + "/" + runway;
		if (route.find(procedure) != std::string::npos) {
			route = std::regex_replace(
				route,
				std::regex("(" + procedure + "|" + airport + ")" + "/?[0-3]?[0-9]?"),
				runwayAssignment);
			return route;
		}
	}
	else {
		runwayAssignment = airport + "/" + runway;
		if (route.find(airport) != std::string::npos) {
			route = std::regex_replace(
				route,
				std::regex("(" + airport + ")" + "/?[0-3]?[0-9]?"),
				runwayAssignment);
			return route;
		}
	}

	if (departure) {
		route = runwayAssignment + " " + route;
	}
	else {
		route += " " + runwayAssignment;
	}
	return route;
}

inline std::string NextAvailableSquawk(
	const std::string& squawkPrefix,
	const std::unordered_set<std::string>& assignedSquawks,
	int& nextAvail)
{
	bool wasReset = false;
	int start = nextAvail;
	if (start > 78) start = 1;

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
		squawkSuffix.insert(squawkSuffix.begin(), 2 - squawkSuffix.length(), '0');
		std::string transponder = squawkPrefix + squawkSuffix;

		if (assignedSquawks.find(transponder) == assignedSquawks.end()) {
			nextAvail = i + 1;
			return transponder;
		}
	}

	return "";
}
