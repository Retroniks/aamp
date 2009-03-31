// ----------------------------------------------------------------
// File: resourcecontainer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "resourcecontainer.h"

// ----------------------------------------------------------------
// Function:	CResourceContainer
// Description: None
// ----------------------------------------------------------------
NFramework::CResourceContainer::CResourceContainer()
{
}

// ----------------------------------------------------------------
// Function:	~CResourceContainer
// Description: None
// ----------------------------------------------------------------
NFramework::CResourceContainer::~CResourceContainer()
{
	ReleaseAll();
}

// ----------------------------------------------------------------
// Function:	Add
// Description: None
// ----------------------------------------------------------------
void NFramework::CResourceContainer::Add(const CResourceSPtr &Resource)
{
	m_Resources.PushBack(Resource);
}

// ----------------------------------------------------------------
// Function:	ReleaseAll
// Description: None
// ----------------------------------------------------------------
void NFramework::CResourceContainer::ReleaseAll()
{
	m_Resources.Clear();
}
