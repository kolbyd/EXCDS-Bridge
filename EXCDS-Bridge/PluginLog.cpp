#include "PluginLog.h"

#include <Windows.h>
#include <ShlObj.h>
#include <cstdio>
#include <fstream>
#include <mutex>

namespace PluginLog
{
	namespace
	{
		std::mutex g_mutex;

		std::string AppDataPath()
		{
			char path[MAX_PATH] = {};
			if (FAILED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path))) {
				return {};
			}
			return path;
		}

		std::string LogPath()
		{
			const std::string root = AppDataPath();
			if (root.empty()) {
				return {};
			}
			return root + "\\VAATS\\excds-bridge.log";
		}

		std::string ReadFileTrimmed(const std::string& path)
		{
			std::ifstream in(path);
			if (!in) {
				return {};
			}
			std::string token;
			std::getline(in, token);
			while (!token.empty() && (token.back() == '\r' || token.back() == '\n' || token.back() == ' ')) {
				token.pop_back();
			}
			return token;
		}
	}

	void Write(const std::string& message)
	{
		OutputDebugStringA(("EXCDS Bridge: " + message + "\n").c_str());
		const std::string path = LogPath();
		if (path.empty()) {
			return;
		}

		std::lock_guard<std::mutex> lock(g_mutex);
		CreateDirectoryA((AppDataPath() + "\\VAATS").c_str(), nullptr);
		std::ofstream out(path, std::ios::app);
		if (!out) {
			return;
		}

		SYSTEMTIME now{};
		GetLocalTime(&now);
		char stamp[32] = {};
		sprintf_s(
			stamp,
			"%04u-%02u-%02u %02u:%02u:%02u",
			now.wYear,
			now.wMonth,
			now.wDay,
			now.wHour,
			now.wMinute,
			now.wSecond
		);
		out << stamp << " " << message << "\n";
	}

	std::string ReadHandshakeToken()
	{
		const std::string root = AppDataPath();
		if (root.empty()) {
			return {};
		}

		const char* folders[] = {
			"\\VAATS\\excds-bridge.token",
			"\\vaats\\excds-bridge.token",
			"\\VAATS (development)\\excds-bridge.token",
			"\\vaats (development)\\excds-bridge.token",
		};

		for (const char* folder : folders) {
			const std::string token = ReadFileTrimmed(root + folder);
			if (!token.empty()) {
				return token;
			}
		}
		return {};
	}
}
