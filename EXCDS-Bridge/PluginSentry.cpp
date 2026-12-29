#include "PluginSentry.h"
#include "sentry_dsn.h"
#include "../protocol/BridgeProtocol.h"

#define SENTRY_BUILD_STATIC 1
#include <sentry.h>

#include <Windows.h>
#include <ShlObj.h>
#include <chrono>
#include <map>
#include <mutex>
#include <regex>
#include <string>

namespace PluginSentry
{
	namespace
	{
		std::mutex g_mutex;
		bool g_started = false;
		std::map<std::string, std::chrono::steady_clock::time_point> g_lastSent;

		std::string AppDataPath()
		{
			char path[MAX_PATH] = {};
			if (FAILED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path))) {
				return {};
			}
			return path;
		}

		std::string Scrub(const std::string& input)
		{
			std::string value = input;
			value = std::regex_replace(
				value,
				std::regex(R"(([A-Za-z]:\\|/)Users[/\\][^/\\]+)", std::regex::icase),
				"[user-profile]"
			);
			value = std::regex_replace(
				value,
				std::regex(R"(\bCID[:\s#]*\d{6,8}\b)", std::regex::icase),
				"CID [Filtered]"
			);
			value = std::regex_replace(
				value,
				std::regex(R"(\bcallsign\s+[A-Z0-9_]{2,12}\b)", std::regex::icase),
				"callsign [Filtered]"
			);
			value = std::regex_replace(
				value,
				std::regex(R"(\b[A-Z]{4}_(?:TWR|GND|APP|DEP|CTR|FSS|DEL|RMP)\b)"),
				"[callsign]"
			);
			value = std::regex_replace(
				value,
				std::regex(R"(\b(authorization|bearer|token|cookie)\b\s*[:=]?\s*[^\s,;]+)", std::regex::icase),
				"$1 [Filtered]"
			);
			return value;
		}

		bool ShouldRateLimit(const std::string& message)
		{
			const auto now = std::chrono::steady_clock::now();
			const auto found = g_lastSent.find(message);
			if (found != g_lastSent.end() && now - found->second < std::chrono::seconds(30)) {
				return true;
			}
			g_lastSent[message] = now;
			return false;
		}

		sentry_value_t BeforeSend(sentry_value_t event, sentry_hint_t*, void*)
		{
			sentry_value_t message = sentry_value_get_by_key(event, "message");
			if (!sentry_value_is_null(message)) {
				sentry_value_t formatted = sentry_value_get_by_key(message, "formatted");
				const char* text = sentry_value_as_string(formatted);
				if (text) {
					const std::string scrubbed = Scrub(text);
					sentry_value_set_by_key(message, "formatted", sentry_value_new_string(scrubbed.c_str()));
				}
			}
			return event;
		}
	}

	void Init()
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		if (g_started) {
			return;
		}

		const std::string dsn = EXCDS_SENTRY_DSN;
		if (dsn.empty()) {
			return;
		}

		const std::string root = AppDataPath();
		if (root.empty()) {
			return;
		}

		const std::string vaatsDir = root + "\\VAATS";
		const std::string databasePath = vaatsDir + "\\sentry-bridge";
		CreateDirectoryA(vaatsDir.c_str(), nullptr);

		sentry_options_t* options = sentry_options_new();
		sentry_options_set_dsn(options, dsn.c_str());
		sentry_options_set_database_path(options, databasePath.c_str());
		const std::string release =
			std::string("excds-bridge@") + BridgeProtocol::PLUGIN_VERSION;
		sentry_options_set_release(options, release.c_str());
		sentry_options_set_environment(options, "production");
		sentry_options_set_backend(options, nullptr);
		sentry_options_set_before_send(options, BeforeSend, nullptr);
		if (sentry_init(options) != 0) {
			return;
		}

		sentry_set_tag("component", "excds-bridge");
		g_started = true;
	}

	void Close()
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		if (!g_started) {
			return;
		}
		sentry_close();
		g_started = false;
	}

	void CaptureMessage(const std::string& message)
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		if (!g_started) {
			return;
		}

		const std::string scrubbed = Scrub(message);
		if (ShouldRateLimit(scrubbed)) {
			return;
		}

		sentry_capture_event(sentry_value_new_message_event(
			SENTRY_LEVEL_ERROR,
			"excds-bridge",
			scrubbed.c_str()
		));
	}
}
