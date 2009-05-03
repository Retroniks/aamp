// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: profiler.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASE_INCLUDE
#error "Included from base.h only"
#endif

#ifdef D_CONF_PROFILE

namespace NFramework
{
	// We cannot include other headers here so we have to declare all needed symbols
	fp64 OS_GetTime64();
	int32 Hash32(const char *);

	template <typename T> class TPodArray;

	// Constants
	enum
	{
		PROF_MAX_SUBSCOPES = 256
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		SScope
	// Description: Profiler scope
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	struct SScope
	{
		SScope(const char *pName, int32 Hash) : 
			m_pName(pName), m_Hash(Hash), m_nScopes(0), m_nRecursiveCalls(0), m_CurrentRecursiveCall(0) { }

		int32					m_Hash;							// Hash value of name
		int16					m_nScopes;						// Number of subscopes
		int16					m_nRecursiveCalls;				// Number of recursive calls
		int16					m_CurrentRecursiveCall;			// Current recursive call
		fp64					m_TimeSec;						// Execution time in seconds
		SScope*					m_pParentScope;					// Pointer to parent scope
		SScope*					m_pScopes[PROF_MAX_SUBSCOPES];	// Pointers to subscopes
		const char*				m_pName;						// Name of scope
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		SScopeInfo
	// Description: Collected information about a scope
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	struct SScopeInfo
	{
		SScopeInfo() : m_pName(0x0) { }

		const char*				m_pName;						// Name of scope
		fp64					m_TimeSec;						// Total execution time
		int32					m_TimesExecuted;				// Number of times executed
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CProfiler
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CProfiler
	{
	public:
		static void				Reset();

		static void				PushScope(SScope *);
		static void				PopScope(fp64 TimeSec);

		static SScope*			GetRootScope();
		static int32			GetLeafTopList(SScopeInfo *pTopList, int NumberOf);
		static void				DumpToLog(SScope *pScope = 0x0, int CurrentIndent = 0);
		static void				DumpToLogOnReset();

	private:
		static void				UpdateTopList(int MaxSize);

	private:
		static bool				ms_bDumpToLog;
		static SScope*			ms_pScope;						// Active scope
		static SScope			ms_RootScope;					// Root scope
		static TPodArray<SScopeInfo> ms_TopList;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CProfilerMeassureScope
	// Description: Utility class that meassure the execution
	//				time of a given scope
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CProfilerMeassureScope
	{
	public:
		F_FORCEINLINE CProfilerMeassureScope(SScope *pScope)
		{
			CProfiler::PushScope(pScope);
			m_StartTime = OS_GetTime64();
		}

		F_FORCEINLINE ~CProfilerMeassureScope()
		{
			CProfiler::PopScope(OS_GetTime64() - m_StartTime);
		}

	private:
		fp64 m_StartTime;
	};
}

// Profiler macros
#define F_SCOPE(ScopeSym)														\
	static SScope __Scope(#ScopeSym, NFramework::Hash32(#ScopeSym));			\
	NFramework::CProfilerMeassureScope ProfilerMeassureScope(&__Scope);

#else
	
#define F_SCOPE(Scope)

#endif
