// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: profiler.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASEINCLUDE
#error "Included from base.h only"
#endif

#ifdef F_ENABLE_PROFILER

// We cannot include other headers here so we have to declare all needed symbols
fp64 FGetTime64();
uint32 FHash32(const char *);

template <typename T> class FArrayPOD;
template <typename T, bool TMemCopy> class FArray;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScope
// Description: Profiler scope
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FScope
{
	FScope() : m_pName(0x0), m_iSuper(-1) { }
	FScope(const char* pName) : m_pName(pName), m_iSuper(-1) { }

	fp64					m_Time;							// Execution time in seconds
	const char*				m_pName;						// Name of scope
	int32					m_iSuper;						// Index to super-scope
};

typedef FArray<struct FScopeLink, false> FScopeGraph;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FProfiler
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FProfiler
{
public:
	static void				Reset();

	static void				PushScope(FScope *);
	static void				PopScope(fp64 TimeSec);
	static FScope*			AllocScope() { return ms_Heap.New<FScope>(); }

	static void				DumpToLogOnReset();
	static const FArrayPOD<FScope>& GetTopScopes() { return ms_TopScopes; }

private:
	static FScope*			GetActiveScope();
	static void				CompileGraph(FScopeGraph&, bool bCollapse);
	static void				CompileTopList(FScopeGraph&, int MaxSize);
	static void				DumpToLog(FScopeGraph&, int iScope = 0, int CurrentIndent = 0);

private:
	static bool				ms_bDumpToLog;
	static int32			ms_iActiveScope;				// Active scope
	static FScope			ms_RootScope;					// Root scope
	static FArrayPOD<FScope> ms_TopScopes;
	static FArrayPOD<FScope*> ms_AllScopes;
	static FMemHeap_Incremental<> ms_Heap;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FProfilerMeasureScope
// Description: Utility class to measure the execution
//				time of a given scope
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FProfilerMeasureScope
{
public:
	F_FORCEINLINE FProfilerMeasureScope(FScope *pScope)
	{
		FProfiler::PushScope(pScope);
		m_StartTime = FGetTime64();
	}

	F_FORCEINLINE ~FProfilerMeasureScope()
	{
		FProfiler::PopScope(FGetTime64() - m_StartTime);
	}

private:
	fp64 m_StartTime;
};

// Profiler macros
#define F_SCOPE(ScopeSym)											\
	FScope* pScope_ = FProfiler::AllocScope();						\
	pScope_->m_pName = #ScopeSym;									\
	FProfilerMeasureScope ProfilerMeassureScope(pScope_);

#else
	
#define F_SCOPE(Scope)

#endif
	//static FScope __Scope(#ScopeSym, FHash32(#ScopeSym));			\
