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

	// Profile scope
	struct SScope
	{
		SScope() { }
		~SScope();

		fp32				m_TimeMSec;			// Execution time
		const char*			m_pName;			// Name of scope
		SScope*				m_ParentScope;		// Pointer to parent scope
		TPodArray<SScope*>	m_Scopes;			// Pointers to subscopes
	};

	// Profiler class
	class CProfiler
	{
	public:
		static void			Initialize();
		static void			Finalize();
		static void			Reset();

		static void			PushScope(const char *pName);
		static void			PopScope(fp32 TimeSec);

		static SScope*		GetRootScope();
		static void			DumpToLogger(SScope *pScope = 0x0, int CurrentIndent = 0);
		static void			FindTopLeafScopes(SScope **pTopList, int NumberOf);

	private:
		static SScope		m_RootScope;
		static SScope*		m_pActiveScope;
	};

	// 
	class CProfilerScope
	{
	public:
		FW_FORCEINLINE CProfilerScope(const char *pName)
		{
			CProfiler::PushScope(pName);
			m_StartTime = GetTime();
		}

		FW_FORCEINLINE ~CProfilerScope()
		{
			fp32 EndTime = GetTime();
			CProfiler::PopScope(EndTime - m_StartTime);
		}

	private:
		fp32 m_StartTime;
	};
}

// Profiler macros
#define FW_SCOPE(Scope) CProfilerScope ProfilerScope(#Scope);

#else
	
#define FW_SCOPE(Scope)

#endif
