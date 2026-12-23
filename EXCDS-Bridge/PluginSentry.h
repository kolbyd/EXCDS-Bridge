#pragma once

#include <string>

namespace PluginSentry
{
	void Init();
	void Close();
	void CaptureMessage(const std::string& message);
}
