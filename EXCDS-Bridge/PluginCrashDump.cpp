#include "PluginCrashDump.h"
#include "PluginLog.h"

#include <Windows.h>
#include <DbgHelp.h>
#include <ShlObj.h>
#include <string>

namespace PluginCrashDump
{
	namespace
	{
		PVOID g_handler = nullptr;
		HMODULE g_pluginModule = nullptr;

		std::string AppDataPath()
		{
			char path[MAX_PATH] = {};
			if (FAILED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path))) {
				return {};
			}
			return path;
		}

		bool IsFatalCode(DWORD code)
		{
			switch (code) {
			case EXCEPTION_ACCESS_VIOLATION:
			case EXCEPTION_ILLEGAL_INSTRUCTION:
			case EXCEPTION_STACK_OVERFLOW:
			case EXCEPTION_INT_DIVIDE_BY_ZERO:
			case EXCEPTION_PRIV_INSTRUCTION:
			case EXCEPTION_IN_PAGE_ERROR:
				return true;
			default:
				return false;
			}
		}

		bool FaultInPlugin(EXCEPTION_POINTERS* info)
		{
			if (!info || !info->ExceptionRecord || !g_pluginModule) {
				return false;
			}
			HMODULE module = nullptr;
			if (!GetModuleHandleExA(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCSTR>(info->ExceptionRecord->ExceptionAddress),
				&module)) {
				return false;
			}
			return module == g_pluginModule;
		}

		void WriteDump(EXCEPTION_POINTERS* info)
		{
			const std::string root = AppDataPath();
			if (root.empty()) {
				return;
			}
			const std::string dir = root + "\\VAATS";
			CreateDirectoryA(dir.c_str(), nullptr);
			const std::string path = dir + "\\excds-bridge.dmp";

			HANDLE file = CreateFileA(
				path.c_str(),
				GENERIC_WRITE,
				0,
				nullptr,
				CREATE_ALWAYS,
				FILE_ATTRIBUTE_NORMAL,
				nullptr);
			if (file == INVALID_HANDLE_VALUE) {
				return;
			}

			MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
			dumpInfo.ThreadId = GetCurrentThreadId();
			dumpInfo.ExceptionPointers = info;
			dumpInfo.ClientPointers = FALSE;
			MiniDumpWriteDump(
				GetCurrentProcess(),
				GetCurrentProcessId(),
				file,
				MiniDumpNormal,
				info ? &dumpInfo : nullptr,
				nullptr,
				nullptr);
			CloseHandle(file);
			PluginLog::Write("Wrote plugin minidump to " + path);
		}

		LONG CALLBACK VectoredHandler(EXCEPTION_POINTERS* info)
		{
			if (!info || !info->ExceptionRecord) {
				return EXCEPTION_CONTINUE_SEARCH;
			}
			if (!IsFatalCode(info->ExceptionRecord->ExceptionCode)) {
				return EXCEPTION_CONTINUE_SEARCH;
			}
			if (!FaultInPlugin(info)) {
				return EXCEPTION_CONTINUE_SEARCH;
			}
			WriteDump(info);
			return EXCEPTION_CONTINUE_SEARCH;
		}
	}

	void Init()
	{
		if (g_handler) {
			return;
		}
		GetModuleHandleExA(
			GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCSTR>(&Init),
			&g_pluginModule);
		g_handler = AddVectoredExceptionHandler(1, VectoredHandler);
	}

	void Close()
	{
		if (!g_handler) {
			return;
		}
		RemoveVectoredExceptionHandler(g_handler);
		g_handler = nullptr;
	}
}
