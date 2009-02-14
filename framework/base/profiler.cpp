// ----------------------------------------------------------------
// File: profile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef FW_PROFILE

#include "base.h"
#include "log.h"
#include "map.h"
#include "basicfunctors.h"

using namespace NFramework;

int32 CProfiler::ms_NumScopes = 0;
SScope CProfiler::ms_RootScope;
SScope* CProfiler::ms_pScope = 0x0;
TPodArray<SScope*> CProfiler::ms_ScopePool;
TPodArray<SScopeInfo> CProfiler::ms_TopList;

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
	ms_NumScopes = 0;
	ms_RootScope.m_pName = "Root";
	ms_RootScope.m_TimeMSec = 0.0f;
	ms_RootScope.m_ParentScope = 0x0;
	ms_pScope = &ms_RootScope;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::Finalize()
{
	Reset();

	TDeleteFunctor<SScope*> DeleteFunctor;
	ms_ScopePool.ApplyFunctor(DeleteFunctor);
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::Reset()
{
	FW_ASSERT_MSG(ms_pScope->m_ParentScope == 0x0, "Not a good idea to run this function inside a scope");

	// Update top list
	UpdateTopList(10);

	ms_NumScopes = 0;
	ms_RootScope.m_Scopes.Clear();
	ms_pScope = &ms_RootScope;
}

// ----------------------------------------------------------------
// Name:		PushScope
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::PushScope(const char *pName, int32 Hash)
{
	if (ms_NumScopes >= ms_ScopePool.GetSize())
		ms_ScopePool.PushBack(new SScope);

	SScope* pScope = ms_ScopePool[ms_NumScopes++];

	pScope->m_Hash = Hash;
	pScope->m_pName = pName;
	pScope->m_TimeMSec = 0.0f;
	pScope->m_ParentScope = ms_pScope;
	pScope->m_Scopes.Clear();

	ms_pScope->m_Scopes.PushBack(pScope);
	ms_pScope = pScope;
}

// ----------------------------------------------------------------
// Name:		PopScope
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::PopScope(fp32 TimeSec)
{
	ms_pScope->m_TimeMSec = TimeSec * 1000;
	ms_pScope = ms_pScope->m_ParentScope;
}

// ----------------------------------------------------------------
// Name:		GetRootScope
// Description: None
// ----------------------------------------------------------------
SScope* NFramework::CProfiler::GetRootScope()
{
	return &ms_RootScope;
}

// ----------------------------------------------------------------
// Name:		GetLeafTopList
// Description: None
// ----------------------------------------------------------------
int32 NFramework::CProfiler::GetLeafTopList(SScopeInfo *pTopList, int NumberOf)
{
	int32 NumScopes = Min(NumberOf, ms_TopList.GetSize());

	for (int i = 0; i < NumScopes; i++)
		pTopList[i] = ms_TopList[i];

	return NumScopes;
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
		pScope = &ms_RootScope;

	for (int i = 0; i < pScope->m_Scopes.GetSize(); i++)
		DumpToLogger(pScope->m_Scopes[i], NewIndent);
}

// ----------------------------------------------------------------
// Name:		CollectScopeInfo
// Description: None
// ----------------------------------------------------------------
static void CollectScopeInfo(TMap<int32, SScopeInfo> &rScopeInfos, SScope *pScope)
{
	bool IsLeaf = pScope->m_Scopes.IsEmpty();

	//if (IsLeaf)
	{
		SScopeInfo &rScopeInfo = rScopeInfos[pScope->m_Hash];

		if (rScopeInfo.m_pName == 0x0)
		{
			rScopeInfo.m_pName = pScope->m_pName;
			rScopeInfo.m_TimeMSec = 0.0f;
			rScopeInfo.m_TimesExecuted = 0;
		}

		rScopeInfo.m_TimeMSec += pScope->m_TimeMSec;
		rScopeInfo.m_TimesExecuted++;
	}

	for (int i = 0; i < pScope->m_Scopes.GetSize(); i++)
		CollectScopeInfo(rScopeInfos, pScope->m_Scopes[i]);
}

// ----------------------------------------------------------------
// Name:		UpdateTopList
// Description: None
// ----------------------------------------------------------------
void NFramework::CProfiler::UpdateTopList(int MaxSize)
{
	// Collect info
	static TMap<int32, SScopeInfo> ScopeInfos;

	ScopeInfos.Clear();
	CollectScopeInfo(ScopeInfos, &ms_RootScope);

	// Sort
	static TPodArray<SScopeInfo*> SortedArray;
	TMap<int32, SScopeInfo>::CIterator It = ScopeInfos.GetIterator();

	SortedArray.Clear();

	while (It.IsValid())
	{
		int InsertionIndex = -1;

		for (int i = 0; i < SortedArray.GetSize(); i++)
		{
			if (It->m_TimeMSec > SortedArray[i]->m_TimeMSec)
			{
				InsertionIndex = i;
				break;
			}
		}

		if (InsertionIndex != -1)
			SortedArray.InsertAt(InsertionIndex, &*It);
		else
			SortedArray.PushBack(&*It);

		++It;
	}

	// Copy info
	int NumScopesToCopy = Min(MaxSize, SortedArray.GetSize());
	ms_TopList.SetSize(NumScopesToCopy);

	for (int i = 0; i < NumScopesToCopy; i++)
		ms_TopList[i] = *SortedArray[i];
}

#endif
