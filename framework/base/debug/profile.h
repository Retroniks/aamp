// ----------------------------------------------------------------
// File: profile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#ifdef F_ENABLE_PROFILE

#include <framework/base/containers/array.h>
#include <framework/base/memory/allocator_linear.h>

// ----------------------------------------------------------------
// Class:		FScope
// Description: Profiler scope
// ----------------------------------------------------------------
struct FScope
{
	FScope() : m_pName(nullptr), m_iSuper(-1) { }
	FScope(const char* pName) : m_pName(pName), m_iSuper(-1) { }

	const char*	m_pName;					// Name of scope
	int32 m_iSuper;							// Index to super-scope
	fp64 m_Time;							// Execution time in seconds
};

typedef FArray<struct FScopeLink, false> FScopeGraph;

// ----------------------------------------------------------------
// Class:		FProfiler
// Description: N/A
// ----------------------------------------------------------------
class FProfiler
{
public:
	static void Reset();
	static void PushScope(FScope*);
	static void PopScope(fp64 TimeSec);
	static FScope* AllocScope() { return ms_Heap.New<FScope>(); }

	static void TraceScopes();
	static const FArrayPOD<FScope>& GetTopScopes() { return ms_TopScopes; }

private:
	static FScope* GetActiveScope();
	static void CompileGraph(FScopeGraph&, bool bCollapse);
	static void CompileTopList(FScopeGraph&, int MaxSize);
	static void TraceScopes(FScopeGraph&, int iScope = 0, int CurrentIndent = 0);

private:
	static bool ms_bTrace;
	static int32 ms_iActiveScope;
	static FScope ms_RootScope;
	static FArrayPOD<FScope> ms_TopScopes;
	static FArrayPOD<FScope*> ms_AllScopes;
	static FMemoryAllocatorLinear ms_Heap;
};

// ----------------------------------------------------------------
// Class:		FProfileMeasureScope
// Description: Utility class to measure the execution
//				time of a given scope
// ----------------------------------------------------------------
class FProfileMeasureScope
{
public:
	FProfileMeasureScope(FScope* pScope);
	~FProfileMeasureScope();

private:
	fp64 m_StartTime;
};

// Profiler macros
#define F_PROFILER_SCOPE()											\
	FScope* pScope_ = FProfiler::AllocScope();						\
	pScope_->m_pName = __FUNCTION__;								\
	FProfileMeasureScope ProfilerMeassureScope(pScope_);

#else

#define F_PROFILER_SCOPE()

#endif
