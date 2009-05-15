// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: profiler.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef D_CONF_PROFILE

#include <framework/base/map.h>
#include <framework/base/podarray.h>

using namespace NFramework;

bool CProfiler::ms_bDumpToLog = false;
SScope CProfiler::ms_RootScope("Root", 0);
SScope* CProfiler::ms_pScope = &CProfiler::ms_RootScope;
TPodArray<SScopeInfo> CProfiler::ms_TopList;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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
	F_ASSERT2(ms_pScope->m_nScopes < PROF_MAX_SUBSCOPES, "Maximum number of subscopes to low");

	if (pScope != ms_pScope)
	{
		pScope->m_nScopes = 0;
		pScope->m_nRecursiveCalls = 0;
		pScope->m_CurrentRecursiveCall = 0;
		pScope->m_pParentScope = ms_pScope;

		ms_pScope->m_pScopes[ms_pScope->m_nScopes++] = pScope;
		ms_pScope = pScope;
	}
	else
	{
		pScope->m_nRecursiveCalls++;
		pScope->m_CurrentRecursiveCall++;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PopScope
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CProfiler::PopScope(fp64 TimeSec)
{
	if (ms_pScope->m_CurrentRecursiveCall-- == 0)
	{
		ms_pScope->m_TimeSec = TimeSec;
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
int32 NFramework::CProfiler::GetLeafTopList(SScopeInfo *pTopList, int NumberOf)
{
	int32 NumScopes = Min(NumberOf, ms_TopList.GetSize());

	for (int i = 0; i < NumScopes; i++)
		pTopList[i] = ms_TopList[i];

	return NumScopes;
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

		F_TRACE("%s : %f msec\n", pScope->m_pName, pScope->m_TimeSec * 1000);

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
		{
			rScopeInfo.m_pName = pScope->m_pName;
			rScopeInfo.m_TimeSec = 0.0f;
			rScopeInfo.m_TimesExecuted = pScope->m_nRecursiveCalls;
		}

		rScopeInfo.m_TimeSec += pScope->m_TimeSec;
		rScopeInfo.m_TimesExecuted++;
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
			if (It->m_TimeSec > SortedArray[i]->m_TimeSec)
			//if (It->m_TimesExecuted > SortedArray[i]->m_TimesExecuted)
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
