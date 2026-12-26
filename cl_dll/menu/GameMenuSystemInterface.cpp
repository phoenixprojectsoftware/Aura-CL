/****
*
* Copyright (c) 2021-2026 The Phoenix Project Software. Some Rights Reserved.
*
* AURA
*
* Game Menu SYSTEM INTERFACE
*
*
****/

#include "GameMenuSystemInterface.h"
#include "../hud.h"
#include "../cl_util.h"

#include <chrono>

double CGameMenuSystemInterface::GetElapsedTime()
{
	using Clock = std::chrono::steady_clock;

	static const auto start = Clock::now();

	return std::chrono::duration<double>(Clock::now() - start).count();
}

bool CGameMenuSystemInterface::LogMessage(Rml::Log::Type type, const Rml::String& message)
{
	switch (type)
	{
	case Rml::Log::LT_ERROR:
		gEngfuncs.Con_Printf("RmlUi ERROR: %s\n", message.c_str());
		break;
	case Rml::Log::LT_WARNING:
		gEngfuncs.Con_Printf("RmlUi WARNING: %s\n", message.c_str());
		break;
	case Rml::Log::LT_ASSERT:
		gEngfuncs.Con_Printf("RmlUi ASSERT: %s\n", message.c_str());
		break;
	case Rml::Log::LT_DEBUG:
		gEngfuncs.Con_Printf("RmlUi DEBUG: %s\n", message.c_str());
		break;

	default:
		gEngfuncs.Con_Printf("RmlUi says: %s\n", message.c_str());
		break;
	}

	return true;
}
