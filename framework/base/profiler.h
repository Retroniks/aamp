// ----------------------------------------------------------------
// File: profile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BASE_INCLUDE
#error "Included via base.h"
#endif

#ifdef FW_PROFILE

#include "podarray.h"

namespace NFramework
{
	fp32 GetTime();
	int32 GetHash(const char *);

	// Profile scope
	struct SScope
	{
		SScope() { }
		~SScope();

		int32					m_Hash;				// Hash value of name
		const char*				m_pName;			// Name of scope
		fp32					m_TimeMSec;			// Execution time
		SScope*					m_ParentScope;		// Pointer to parent scope
		TPodArray<SScope*>		m_Scopes;			// Pointers to subscopes
	};

	// Profile scope info
	struct SScopeInfo
	{
		SScopeInfo() : m_pName(0x0) { }

		const char*				m_pName;			// Name of scope
		fp32					m_TimeMSec;			// Total execution time
		int32					m_TimesExecuted;	// Number of times executed
	};

	// Profiler class
	class CProfiler
	{
	public:
		static void				Initialize();
		static void				Finalize();
		static void				Reset();

		static void				PushScope(const char *pName, int32 Hash);
		static void				PopScope(fp32 TimeSec);

		static SScope*			GetRootScope();
		static int32			GetLeafTopList(SScopeInfo *pTopList, int NumberOf);
		static void				DumpToLogger(SScope *pScope = 0x0, int CurrentIndent = 0);

	private:
		static void				UpdateTopList(int MaxSize);

	private:
		static int32			ms_NumScopes;
		static SScope*			ms_pScope;			// Active scope
		static SScope			ms_RootScope;		// Root scope
		static TPodArray<SScope*> ms_ScopePool;
		static TPodArray<SScopeInfo> ms_TopList;
	};

	// Profiler utility class
	class CProfilerMeassureScope
	{
	public:
		FW_FORCEINLINE CProfilerMeassureScope(const char *pName, int32 Hash)
		{
			CProfiler::PushScope(pName, Hash);
			m_StartTime = GetTime();
		}

		FW_FORCEINLINE ~CProfilerMeassureScope()
		{
			CProfiler::PopScope(GetTime() - m_StartTime);
		}

	private:
		fp32 m_StartTime;
	};
}

// Profiler macros
#define FW_SCOPE(Scope)															\
	static int32 ScopeHash = NFramework::GetHash(#Scope);						\
	NFramework::CProfilerMeassureScope ProfilerMeassureScope(#Scope, ScopeHash);

#else
	
#define FW_SCOPE(Scope)

#endif
