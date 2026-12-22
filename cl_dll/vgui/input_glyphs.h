/****
*
* Copyright (c) 2021-2026 The Phoenix Project Software. Some Rights Reserved.
*
* AURA
*
* Controller Input Glyphs
*
*
****/

#pragma once

namespace AuraInput
{
	const char* GetBinding(const char* command);

	const char* GetDisplayName(const char* binding);

	bool GetBindingDisplayName(const char* command, char* buffer, int bufferSize);

	bool IsControllerBinding(const char* binding);

	void Init();
}
