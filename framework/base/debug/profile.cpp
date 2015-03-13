// ----------------------------------------------------------------
// File: profile.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_ENABLE_PROFILE

#include <framework/base/containers/map.h>
#include <framework/base/containers/array.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>
#include "profile.h"

bool					FProfiler::ms_bTrace = false;
FScope					FProfiler::ms_RootScope("ROOT");
int32					FProfiler::ms_iActiveScope = 0;
FMemoryAllocatorLinear	FProfiler::ms_Heap;
FArrayPOD<FScope>		FProfiler::ms_TopScopes;
FArrayPOD<FScope*>		FProfiler::ms_AllScopes;

static FMutex			g_ProfileMutex;

struct FScopeLink
{
	FArrayPOD<int16>	m_iSubScopes;
};

static bool Compare(FScope* const& A, FScope* const& B, void* pContext)
{
	return A->m_Time > B->m_Time;
}

FProfileMeasureScope::FProfileMeasureScope(FScope* pScope)
{
	FProfiler::PushScope(pScope);
	m_StartTime = FSystem::GetTime();
}

FProfileMeasureScope::~FProfileMeasureScope()
{
	FProfiler::PopScope(FSystem::GetTime() - m_StartTime);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::Reset()
{
	F_ASSERT(ms_RootScope.m_iSuper == -1);
	F_ASSERT2(ms_iActiveScope == 0, "Not a good idea to run this function inside a scope");

	if (!ms_AllScopes.IsEmpty() && ms_AllScopes[0]->m_iSuper == -1)
	{
		FScopeGraph Graph;
		CompileGraph(Graph, false);
		CompileTopList(Graph, 16);

		if (ms_bTrace)
		{
			ms_bTrace = false;
			TraceScopes(Graph);
		}
	}

	ms_iActiveScope = 0;
	ms_AllScopes.Clear();
	ms_AllScopes.PushBack(&ms_RootScope);
	ms_Heap.Rewind();

	if (ms_Heap.GetSize() == 0)
		ms_Heap.Create(128*1024);
}

// ----------------------------------------------------------------
// Function:	PushScope
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::PushScope(FScope* pScope)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, g_ProfileMutex);

	pScope->m_Time = 0.0f;
	pScope->m_iSuper = ms_iActiveScope;

	ms_iActiveScope = ms_AllScopes.GetLength();
	ms_AllScopes.PushBack(pScope);
}

// ----------------------------------------------------------------
// Function:	PopScope
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::PopScope(fp64 TimeSec)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, g_ProfileMutex);

	FScope* pActiveScope = GetActiveScope();
	pActiveScope->m_Time += TimeSec;
	ms_iActiveScope = pActiveScope->m_iSuper;
}

// ----------------------------------------------------------------
// Function:	CompileGraph
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::CompileGraph(FScopeGraph& rGraph, bool bCollapse)
{
	int nScopes = ms_AllScopes.GetLength();

	rGraph.SetLength(nScopes);

	for (int iScope = 0; iScope < nScopes; iScope++)
	{
		int iSuper = ms_AllScopes[iScope]->m_iSuper;
		if (iSuper != -1)
			rGraph[iSuper].m_iSubScopes.PushBack(iScope);
	}
}

// ----------------------------------------------------------------
// Function:	TraceScopes
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::TraceScopes(FScopeGraph& rGraph, int iScope, int CurrentIndent)
{
	int NewIndent = CurrentIndent;
	for (int i = 0; i < CurrentIndent; i++)
		FLog::Print(" ");

	FScope* pScope = ms_AllScopes[iScope];

	FLog::Print("%s : %f ms\n", pScope->m_pName, pScope->m_Time * 1000);
	NewIndent += 2;

	int nSubScopes = rGraph[iScope].m_iSubScopes.GetLength();

	for (int i = 0; i < nSubScopes; i++)
	{
		int iSubScope = rGraph[iScope].m_iSubScopes[i];
		TraceScopes(rGraph, iSubScope, NewIndent);
	}
}

// ----------------------------------------------------------------
// Function:	TraceScopes
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::TraceScopes()
{
	ms_bTrace = true;
}

// ----------------------------------------------------------------
// Function:	CompileTopList
// Description: N/A
// ----------------------------------------------------------------
void FProfiler::CompileTopList(FScopeGraph& rGraph, int MaxSize)
{
	FArrayPOD<FScope*> SortedScopes;

	// Append all scopes except the root
	SortedScopes.Append(ms_AllScopes.GetPtr()+1, ms_AllScopes.GetLength()-1);
	SortedScopes.Sort(Compare);

	// Copy info
	int nScopesToCopy = FMin(MaxSize, SortedScopes.GetLength());
	ms_TopScopes.SetLength(nScopesToCopy);

	for (int i = 0; i < nScopesToCopy; i++)
		ms_TopScopes[i] = *SortedScopes[i];
}

// ----------------------------------------------------------------
// Function:	GetActiveScope
// Description: N/A
// ----------------------------------------------------------------
FScope* FProfiler::GetActiveScope()
{
	return ms_AllScopes[ms_iActiveScope];
}

#endif
