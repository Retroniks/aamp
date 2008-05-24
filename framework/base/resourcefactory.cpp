// ----------------------------------------------------------------
// File: resourcefactory.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash.h>
#include "resourcefactory.h"

int NFramework::CResourceFactory::ms_NumCreators = 0;
NFramework::CResourceFactory::SCreator NFramework::CResourceFactory::ms_Creators[NFramework::CResourceFactory::MAX_RESOURCE_CREATORS];

// ----------------------------------------------------------------
// Name:		AddCreator
// Description: None
// ----------------------------------------------------------------
void NFramework::CResourceFactory::AddCreator(const char *pFormat, IResourceCreator *pCreator)
{
	Assert(ms_NumCreators < MAX_RESOURCE_CREATORS);
	ms_Creators[ms_NumCreators].m_Format = GetHash(pFormat);
	ms_Creators[ms_NumCreators].m_Creator.Reset(pCreator);
	ms_NumCreators++;
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
NFramework::CSharedResourcePtr NFramework::CResourceFactory::Create(CInputStream &Stream)
{
	int Format = GetHash(Stream.GetFormat());

	for (int i = 0; i < ms_NumCreators; i++)
	{
		if (ms_Creators[i].m_Format == Format)
			return ms_Creators[i].m_Creator->Create(Stream);
	}

	return CSharedResourcePtr();
}
