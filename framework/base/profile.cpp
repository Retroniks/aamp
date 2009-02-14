// ----------------------------------------------------------------
// File: profile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef FW_PROFILE

#include "log.h"
#include "base.h"
#include "basicfunctors.h"

using namespace NFramework;

SScope CProfiler::m_RootScope;
SScope* CProfiler::m_pActiveScope = 0x0;

// ----------------------------------------------------------------
// Name:		~SScope
// Description: None
// ----------------------------------------------------------------
NFramework::SScope::~SScope()
{
	TDeleteFunctor<SScope*> DeleteFunctor;
	m_Scopes.ApplyFunctor(DeleteFunctor);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::Initialize()
{
	m_RootScope.m_pName = "Root";
	m_RootScope.m_TimeMSec = 0.0f;
	m_RootScope.m_ParentScope = 0x0;
	m_pActiveScope = &m_RootScope;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::Finalize()
{
	Reset();
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::Reset()
{
	TDeleteFunctor<SScope*> DeleteFunctor;
	m_RootScope.m_Scopes.ApplyFunctor(DeleteFunctor);
	m_RootScope.m_Scopes.Clear();
	m_pActiveScope = &m_RootScope;
}

// ----------------------------------------------------------------
// Name:		PushScope
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::PushScope(const char *pName)
{
	SScope* pScope = new SScope;

	pScope->m_pName = pName;
	pScope->m_ParentScope = m_pActiveScope;

	m_pActiveScope->m_Scopes.PushBack(pScope);
	m_pActiveScope = pScope;
}

// ----------------------------------------------------------------
// Name:		PopScope
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::PopScope(fp32 TimeSec)
{
	m_pActiveScope->m_TimeMSec = TimeSec * 1000;
	m_pActiveScope = m_pActiveScope->m_ParentScope;
}

// ----------------------------------------------------------------
// Name:		GetRootScope
// Description: None
// ----------------------------------------------------------------
SScope* NFramework::CProfiler::GetRootScope()
{
	return &m_RootScope;
}

// ----------------------------------------------------------------
// Name:		DumpToLogger
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::DumpToLogger(SScope *pScope, int CurrentIndent)
{
	int NewIndent = CurrentIndent;

	if (pScope != 0x0)
	{
		for (int i = 0; i < CurrentIndent; i++)
			CLog::Write(" ");
		CLog::Write("%s : %f msec\n", pScope->m_pName, pScope->m_TimeMSec);

		NewIndent += 2;
	}
	else
		pScope = &m_RootScope;

	for (int i = 0; i < pScope->m_Scopes.GetSize(); i++)
		DumpToLogger(pScope->m_Scopes[i], NewIndent);
}

// ----------------------------------------------------------------
// Name:		FindTopLeafScopes
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::FindTopLeafScopes(SScope **pTopList, int NumberOf)
{
	FW_BREAKPOINT();
}

#endif
