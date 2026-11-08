#include "KeyboardBridge.h"

#include <stdexcept>
#include <vector>

namespace KeyboardBridge
{
	namespace
	{
		struct HandleData {
			unsigned long process_id;
			HWND window_handle;
		};

		BOOL isMainWindow(HWND handle)
		{
			return GetWindow(handle, GW_OWNER) == nullptr && IsWindowVisible(handle);
		}

		BOOL CALLBACK enumWindowsCallback(HWND handle, LPARAM lParam)
		{
			try {
				auto& data = *reinterpret_cast<HandleData*>(lParam);
				unsigned long process_id = 0;
				GetWindowThreadProcessId(handle, &process_id);

				if (data.process_id != process_id || !isMainWindow(handle)) {
					return TRUE;
				}

				data.window_handle = handle;
				return FALSE;
			}
			catch (...) {
				OutputDebugString("Error in enumWindowsCallback");
				return FALSE;
			}
		}

		HWND findMainWindow(unsigned long process_id)
		{
			try {
				HandleData data{ process_id, nullptr };
				EnumWindows(enumWindowsCallback, reinterpret_cast<LPARAM>(&data));
				return data.window_handle;
			}
			catch (...) {
				OutputDebugString("Error finding main window");
				return nullptr;
			}
		}

		void ToggleCapsLock()
		{
			INPUT input[2] = {};
			input[0].type = INPUT_KEYBOARD;
			input[0].ki.wVk = VK_CAPITAL;
			input[0].ki.dwFlags = 0;
			input[1] = input[0];
			input[1].ki.dwFlags = KEYEVENTF_KEYUP;
			if (SendInput(2, input, sizeof(INPUT)) != 2) {
				OutputDebugString("Warning: Caps Lock toggle SendInput failed");
			}
		}
	}

	std::mutex& SendMutex()
	{
		static std::mutex mutex;
		return mutex;
	}

	void SleepMs(DWORD ms)
	{
		Sleep(ms);
	}

	void ReturnToCommandLine()
	{
		SendPresses({ kEsc });
		SleepMs(kPostEscMs);
		SendPresses({ kEsc });
		SleepMs(kPostEscMs);
	}

	CapsLockGuard::CapsLockGuard()
		: wasOn_((GetKeyState(VK_CAPITAL) & 1) != 0)
	{
		if (wasOn_) {
			ToggleCapsLock();
		}
	}

	CapsLockGuard::~CapsLockGuard()
	{
		if (wasOn_) {
			ToggleCapsLock();
		}
	}

	void FocusEuroScopeWindow()
	{
		const HWND mainWindow = findMainWindow(GetCurrentProcessId());
		if (mainWindow == nullptr) {
			throw std::runtime_error("Could not find main window");
		}

		const DWORD currentThreadId = GetCurrentThreadId();
		const HWND foregroundWindow = GetForegroundWindow();
		const DWORD foregroundThreadId = foregroundWindow
			? GetWindowThreadProcessId(foregroundWindow, nullptr)
			: 0;
		const DWORD targetThreadId = GetWindowThreadProcessId(mainWindow, nullptr);

		const bool attachForeground = foregroundThreadId != 0
			&& foregroundThreadId != currentThreadId;
		const bool attachTarget = targetThreadId != 0
			&& targetThreadId != currentThreadId
			&& targetThreadId != foregroundThreadId;

		if (attachForeground) {
			AttachThreadInput(currentThreadId, foregroundThreadId, TRUE);
		}
		if (attachTarget) {
			AttachThreadInput(currentThreadId, targetThreadId, TRUE);
		}

		const BOOL focused = SetForegroundWindow(mainWindow);

		if (attachTarget) {
			AttachThreadInput(currentThreadId, targetThreadId, FALSE);
		}
		if (attachForeground) {
			AttachThreadInput(currentThreadId, foregroundThreadId, FALSE);
		}

		if (!focused) {
			throw std::runtime_error("Could not bring EuroScope window to foreground");
		}
	}

	void SendPresses(const std::vector<WORD>& message)
	{
		if (message.empty()) {
			return;
		}

		std::vector<INPUT> vec;
		vec.reserve(message.size() * 2);

		for (const auto ch : message) {
			INPUT input{};
			input.type = INPUT_KEYBOARD;
			input.ki.dwFlags = KEYEVENTF_SCANCODE;
			input.ki.time = 0;
			input.ki.wVk = 0;
			input.ki.wScan = ch;
			input.ki.dwExtraInfo = 1;
			vec.push_back(input);

			input.ki.dwFlags |= KEYEVENTF_KEYUP;
			vec.push_back(input);
		}

		const UINT result = SendInput(static_cast<UINT>(vec.size()), vec.data(), sizeof(INPUT));
		if (result != vec.size()) {
			throw std::runtime_error("Not all keyboard inputs were sent successfully");
		}
	}

	void SendString(const std::string& str)
	{
		if (str.empty()) {
			return;
		}

		std::vector<INPUT> vec;
		vec.reserve(str.length() * 2);

		for (const unsigned char ch : str) {
			INPUT input{};
			input.type = INPUT_KEYBOARD;
			input.ki.wVk = 0;
			input.ki.wScan = static_cast<WORD>(ch);
			input.ki.dwFlags = KEYEVENTF_UNICODE;
			vec.push_back(input);

			input.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
			vec.push_back(input);
		}

		const UINT result = SendInput(static_cast<UINT>(vec.size()), vec.data(), sizeof(INPUT));
		if (result != vec.size()) {
			throw std::runtime_error("Not all keyboard string inputs were sent successfully");
		}
	}
}
