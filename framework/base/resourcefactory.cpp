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
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CResourceSP NFramework::CResourceFactory::Create(CInputStream &rStream)
{
	int32 FormatHash = rStream.GetFormatHash();

	for (int i = 0; i < ms_nLoaders; i++)
	{
		if (ms_Loaders[i].m_FormatHash == FormatHash)
			return ms_Loaders[i].m_Loader->Create(rStream, rStream.GetSourceHash());
	}

	return CResourceSP();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CResourceSP CResourceFactory::Create(CInputStream &rStream, int32 SourceHash, int32 FormatHash)
{
	for (int i = ms_nLoaders; i--;)
	{
		if (ms_Loaders[i].m_FormatHash == FormatHash)
			return ms_Loaders[i].m_Loader->Create(rStream, SourceHash);
	}

	return CResourceSP();
}
