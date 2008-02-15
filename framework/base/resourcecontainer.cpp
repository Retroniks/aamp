// ----------------------------------------------------------------
// File: resourcecontainer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "resourcecontainer.h"

// ----------------------------------------------------------------
// Name:		CResourceContainer
// Description: None
// ----------------------------------------------------------------
NFramework::CResourceContainer::CResourceContainer()
{
}

// ----------------------------------------------------------------
// Name:		~CResourceContainer
// Description: None
// ----------------------------------------------------------------
NFramework::CResourceContainer::~CResourceContainer()
{
	ReleaseAll();
}

// ----------------------------------------------------------------
// Name:		Add
// Description: None
// ----------------------------------------------------------------
void NFramework::CResourceContainer::Add(const CSharedResourcePtr &Resource)
{
	m_Resources.InsertLast(Resource);
}

// ----------------------------------------------------------------
// Name:		ReleaseAll
// Description: None
// ----------------------------------------------------------------
void NFramework::CResourceContainer::ReleaseAll()
{
	m_Resources.Clear();
}
