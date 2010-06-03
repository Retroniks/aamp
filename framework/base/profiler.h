// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: profiler.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASEINCLUDE
#error "Included from base.h only"
#endif

#ifdef F_CONF_PROFILE

// We cannot include other headers here so we have to declare all needed symbols
fp64 FGetTime64();
uint32 FHash32(const char *);

template <typename T> class FArrayPOD;

// Constants
enum
{
	PROF_MAX_SUBSCOPES = 32
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScope
// Description: Profiler scope
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FScope
{
	FScope(const char *pName, uint32 Hash) : 
		m_pName(pName), m_Hash(Hash), m_nScopes(0), m_nCalls(0), m_CurrentCall(0) { }

	uint32					m_Hash;							// Hash value of name
	int16					m_nScopes;						// Number of subscopes
	int16					m_nCalls;						// Number of calls
	int16					m_CurrentCall;					// Current call
	fp64					m_Time;							// Execution time in seconds
	FScope*					m_pParentScope;					// Pointer to parent scope
	FScope*					m_pScopes[PROF_MAX_SUBSCOPES];	// Pointers to subscopes
	const char*				m_pName;						// Name of scope
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScopeInfo
// Description: Collected information about a scope
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FScopeInfo
{
	FScopeInfo() : m_pName(0x0), m_Time(0.0f), m_nCalls(0) { }

	const char*				m_pName;						// Name of scope
	fp64					m_Time;							// Total execution time
	int32					m_nCalls;						// Number of times executed
};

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

	static FScope*			GetRootScope();
	static int32			GetLeafTopList(FScopeInfo *pTopList, int NumberOf);
	static void				DumpToLog(FScope *pScope = 0x0, int CurrentIndent = 0);
	static void				DumpToLogOnReset();

private:
	static void				UpdateTopList(int MaxSize);

private:
	static bool				ms_bDumpToLog;
	static FScope*			ms_pScope;						// Active scope
	static FScope			ms_RootScope;					// Root scope
	static FArrayPOD<FScopeInfo> ms_TopList;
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
#define F_SCOPE(ScopeSym)														\
	static FScope __Scope(#ScopeSym, FHash32(#ScopeSym));			\
	FProfilerMeasureScope ProfilerMeassureScope(&__Scope);

#else
	
#define F_SCOPE(Scope)

#endif
