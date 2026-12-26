/****
*
* Copyright (c) 2021-2026 The Phoenix Project Software. Some Rights Reserved.
*
* AURA
*
* Game Menu FILE INTERFACE
*
*
****/

#include "GameMenuFileInterface.h"
#include "../hud.h"
#include "../cl_util.h"

#include <cstdio>
#include <cstring>
#include <new>

namespace
{
	struct GameMenuFile
	{
		unsigned char* data;
		size_t length;
		size_t position;
	};
}

Rml::FileHandle CGameMenuFileInterface::Open(const Rml::String& path)
{
	if (path.empty())
		return 0;

	int length = 0;

	unsigned char* data = gEngfuncs.COM_LoadFile(path.c_str(), 5, &length);

	if (!data || length < 0)
	{
		if (data)
			gEngfuncs.COM_FreeFile(data);

		gEngfuncs.Con_Printf("CGameMenuFileInterface: failed to open %s\n", path.c_str());
		return 0;
	}

	GameMenuFile* pFile = new (std::nothrow) GameMenuFile;

	if (!pFile)
	{
		gEngfuncs.COM_FreeFile(data);
		return 0;
	}

	pFile->data = data;
	pFile->length = static_cast<size_t>(length);
	pFile->position = 0;

	gEngfuncs.Con_DPrintf("CGameMenuFileInterface: opened %s (%d bytes)\n", path.c_str(), length);

	return reinterpret_cast<Rml::FileHandle>(pFile);
}

void CGameMenuFileInterface::Close(Rml::FileHandle file)
{
	GameMenuFile* pFile = reinterpret_cast<GameMenuFile*>(file);

	if (!pFile)
		return;

	gEngfuncs.COM_FreeFile(pFile->data);

	delete pFile;
}

size_t CGameMenuFileInterface::Read(void* buffer, size_t size, Rml::FileHandle file)
{
	GameMenuFile* pFile = reinterpret_cast<GameMenuFile*>(file);

	if (!pFile || !buffer || size == 0)
		return 0;

	const size_t remaining = pFile->length - pFile->position;

	if (size > remaining)
		size = remaining;

	if (size == 0)
		return 0;

	memcpy(buffer, pFile->data + pFile->position, size);

	pFile->position += size;

	return size;
}

bool CGameMenuFileInterface::Seek(Rml::FileHandle file, long offset, int origin)
{
	GameMenuFile* pFile = reinterpret_cast<GameMenuFile*>(file);

	if (!pFile)
		return false;

	long base = 0;

	switch (origin)
	{
	case SEEK_SET:
		base = 0;
		break;
	case SEEK_CUR:
		base = static_cast<long>(pFile->position);
		break;
	case SEEK_END:
		base = static_cast<long>(pFile->length);
		break;
	default:
		return false;
	}

	if (offset < -base || offset > static_cast<long>(pFile->length) - base)
		return false;

	pFile->position = static_cast<size_t>(base + offset);

	return true;
}

size_t CGameMenuFileInterface::Tell(Rml::FileHandle file)
{
	GameMenuFile* pFile = reinterpret_cast<GameMenuFile*>(file);

	if (!pFile)
		return 0;

	return pFile->position;
}
