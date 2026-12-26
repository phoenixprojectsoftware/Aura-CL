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

#pragma once

#include <rmlui/Core/SystemInterface.h>

class CGameMenuSystemInterface final : public Rml::SystemInterface
{
public:
	double GetElapsedTime() override;
	bool LogMessage(Rml::Log::Type type, const Rml::String& message) override;
};
