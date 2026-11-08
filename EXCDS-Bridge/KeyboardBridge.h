#pragma once

#include <mutex>
#include <string>
#include <vector>
#include <Windows.h>

namespace KeyboardBridge
{
	std::mutex& SendMutex();

	void SleepMs(DWORD ms);
	void FocusEuroScopeWindow();
	void ReturnToCommandLine();
	void SendPresses(const std::vector<WORD>& message);
	void SendString(const std::string& str);

	class CapsLockGuard
	{
	public:
		CapsLockGuard();
		~CapsLockGuard();

		CapsLockGuard(const CapsLockGuard&) = delete;
		CapsLockGuard& operator=(const CapsLockGuard&) = delete;

	private:
		bool wasOn_;
	};

	constexpr DWORD kFocusSettleMs = 50;
	constexpr DWORD kPostEscMs = 40;
	constexpr DWORD kOpenChatMs = 250;
	constexpr DWORD kPostSendMs = 100;

	constexpr WORD kEnter = 0x1c;
	constexpr WORD kEsc = 0x01;
	constexpr WORD kNumpadPlus = 0x4e;
	constexpr WORD kBracketClose = 0x1b;
	constexpr WORD kBackspace = 0x0E;
}
