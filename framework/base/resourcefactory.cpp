// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: resourcefactory.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/hash.h>
#include "resourcefactory.h"

using namespace NFramework;

int NFramework::CResourceFactory::ms_nLoaders = 0;
NFramework::CResourceFactory::SLoader NFramework::CResourceFactory::ms_Loaders[NFramework::CResourceFactory::MAX_RESOURCE_LOADERS];

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CResourceSP NFramework::CResourceFactory::Load(CInputStream &rStream)
{
	if (rStream.IsReady())
	{
		int32 FormatHash = rStream.GetFormatHash();

		for (int i = 0; i < ms_nLoaders; i++)
		{
			if (ms_Loaders[i].m_FormatHash == FormatHash)
				return ms_Loaders[i].m_Loader->Load(rStream, rStream.GetSourceHash());
		}
	}

	return CResourceSP();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CResourceSP CResourceFactory::Load(CInputStream &rStream, int32 SourceHash, int32 FormatHash)
{
	if (rStream.IsReady())
	{
		for (int i = ms_nLoaders; i--;)
		{
			if (ms_Loaders[i].m_FormatHash == FormatHash)
				return ms_Loaders[i].m_Loader->Load(rStream, SourceHash);
		}
	}

	return CResourceSP();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reload
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CResourceFactory::Reload(CInputStream &rStream, int32 SourceHash)
{
	if (rStream.IsReady())
	{
		int32 FormatHash = rStream.GetFormatHash();

		for (int i = 0; i < ms_nLoaders; i++)
		{
			if (ms_Loaders[i].m_FormatHash == FormatHash)
				return ms_Loaders[i].m_Loader->Reload(rStream, rStream.GetSourceHash());
		}
	}

	return false;
}
