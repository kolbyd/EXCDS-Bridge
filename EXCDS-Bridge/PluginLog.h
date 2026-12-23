#pragma once

#include <string>

namespace PluginLog
{
	void Write(const std::string& message);
	std::string ReadHandshakeToken();
}
