// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: profiler.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef D_CONF_PROFILE

#include <framework/base/map.h>
#include <framework/base/podarray.h>

using namespace NFramework;

bool					CProfiler::ms_bDumpToLog = false;
SScope					CProfiler::ms_RootScope("Root", 0);
SScope*					CProfiler::ms_pScope = &CProfiler::ms_RootScope;
TPodArray<SScopeInfo>	CProfiler::ms_TopList;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CProfiler::Reset()
{
	F_ASSERT2(ms_pScope->m_pParentScope == 0x0, "Not a good idea to run this function inside a scope");

	if (ms_bDumpToLog)
	{
		ms_bDumpToLog = false;
		DumpToLog();
	}

	// Update top list
	UpdateTopList(10);

	ms_RootScope.m_nScopes = 0;
	ms_pScope = &ms_RootScope;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PushScope
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CProfiler::PushScope(SScope *pScope)
{
	F_ASSERT2(ms_pScope->m_nScopes < PROF_MAX_SUBSCOPES, "Maximum number of subscopes reached");

	if (pScope != ms_pScope)
	{
		for (int i = ms_pScope->m_nScopes; i--;)
		{
			if (ms_pScope->m_pScopes[i]->m_Hash == pScope->m_Hash)
			{
				pScope->m_nScopes = 0;
				pScope->m_nCalls++;
				pScope->m_CurrentCall++;
				pScope->m_pParentScope = ms_pScope;
				ms_pScope = pScope;
				return;
			}
		}

		pScope->m_Time = 0.0f;
		pScope->m_nScopes = 0;
		pScope->m_nCalls = 1;
		pScope->m_CurrentCall = 1;
		pScope->m_pParentScope = ms_pScope;

		ms_pScope->m_pScopes[ms_pScope->m_nScopes++] = pScope;
		ms_pScope = pScope;
	}
	else
	{
		pScope->m_nCalls++;
		pScope->m_CurrentCall++;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PopScope
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CProfiler::PopScope(fp64 TimeSec)
{
	if (ms_pScope->m_CurrentCall-- == 1)
	{
		ms_pScope->m_Time += TimeSec;
		ms_pScope = ms_pScope->m_pParentScope;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetRootScope
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SScope* NFramework::CProfiler::GetRootScope()
{
	return &ms_RootScope;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLeafTopList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::CProfiler::GetLeafTopList(SScopeInfo *pTopList, int MaxScopes)
{
	int32 nScopes = Min(MaxScopes, ms_TopList.GetSize());

	for (int i = 0; i < nScopes; i++)
		pTopList[i] = ms_TopList[i];

	return nScopes;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DumpToLog
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CProfiler::DumpToLog(SScope *pScope, int CurrentIndent)
{
	int NewIndent = CurrentIndent;

	if (pScope != 0x0)
	{
		for (int i = 0; i < CurrentIndent; i++)
			F_TRACE(" ");

		F_TRACE("%s : x%i : %f ms\n", pScope->m_pName, pScope->m_nCalls, pScope->m_Time * 1000);

		NewIndent += 2;
	}
	else
		pScope = &ms_RootScope;

	for (int i = 0; i < pScope->m_nScopes; i++)
		DumpToLog(pScope->m_pScopes[i], NewIndent);
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DumpToLogOnReset
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CProfiler::DumpToLogOnReset()
{
	ms_bDumpToLog = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CollectScopeInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void CollectScopeInfo(TMap<int32, SScopeInfo> &rScopeInfos, SScope *pScope)
{
	bool bLeaf = pScope->m_nScopes == 0;

	//if (bLeaf)
	{
		SScopeInfo &rScopeInfo = rScopeInfos[pScope->m_Hash];

		if (rScopeInfo.m_pName == 0x0)
			rScopeInfo.m_pName = pScope->m_pName;

		rScopeInfo.m_Time += pScope->m_Time;
		rScopeInfo.m_nCalls += pScope->m_nCalls;
	}

	for (int i = 0; i < pScope->m_nScopes; i++)
		CollectScopeInfo(rScopeInfos, pScope->m_pScopes[i]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateTopList
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
			if (It->m_Time > SortedArray[i]->m_Time)
			//if (It->m_nCalls > SortedArray[i]->m_nCalls)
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
	int nScopesToCopy = Min(MaxSize, SortedArray.GetSize());
	ms_TopList.SetSize(nScopesToCopy);

	for (int i = 0; i < nScopesToCopy; i++)
		ms_TopList[i] = *SortedArray[i];
}

#endif
