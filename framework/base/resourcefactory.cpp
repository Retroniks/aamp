// ----------------------------------------------------------------
// File: resourcefactory.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include "resourcefactory.h"

int NFramework::CResourceFactory::ms_NumLoaders = 0;
NFramework::CResourceFactory::SLoader NFramework::CResourceFactory::ms_Loaders[NFramework::CResourceFactory::MAX_RESOURCE_LOADERS];

// ----------------------------------------------------------------
// Name:		AddLoader
// Description: None
// ----------------------------------------------------------------
void NFramework::CResourceFactory::AddLoader(const char *pFormat, IResourceLoader *pLoader)
{
	FW_ASSERT(ms_NumLoaders < MAX_RESOURCE_LOADERS);
	ms_Loaders[ms_NumLoaders].m_FormatHash = GetHash(pFormat);
	ms_Loaders[ms_NumLoaders].m_Loader.Reset(pLoader);
	ms_NumLoaders++;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
NFramework::CResourceSPtr NFramework::CResourceFactory::Create(CInputStream &Stream)
{
	int Format = GetHash(Stream.GetFormat());

	for (int i = 0; i < ms_NumLoaders; i++)
	{
		if (ms_Loaders[i].m_FormatHash == Format)
			return ms_Loaders[i].m_Loader->Create(Stream);
	}

	return CResourceSPtr();
}
