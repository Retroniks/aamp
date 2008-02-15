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
void NFramework::CResourceFactory::AddCreator(const char *pFormat, CResourceCreator *pCreator)
{
	Assert(ms_NumCreators < MAX_RESOURCE_CREATORS);
	ms_Creators[ms_NumCreators++] = SCreator(GetHash(pFormat), pCreator);
}

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
NFramework::CSharedResourcePtr NFramework::CResourceFactory::Create(CInputStream &Stream)
{
	int Format = GetHash(Stream.GetFormat());

	for (int i = 0; ms_Creators[i].m_pCreator != 0x0; i++)
	{
		if (ms_Creators[i].m_Format == Format)
			return ms_Creators[i].m_pCreator->Create(Stream);
	}

	return CSharedResourcePtr();
}
