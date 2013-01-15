// ----------------------------------------------------------------
// File: debug.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// Breakpoint
#if defined F_DISALLOW_COPY_AND_ASSIGN
#	define F_BREAKPOINT				__debugbreak()
#elif defined F_COMPILER_GCC
#	define F_BREAKPOINT				__builtin_trap()
#else
#	error "F_BREAKPOINT not defined for this compiler"
#endif

// Assert
#ifdef F_ENABLE_ASSERT
	void FAssertHandler(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line);

#	define F_ASSERT(p)				if(p) {} else { FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT; }
#	define F_ASSERT2(p, m)			if(p) {} else { FAssertHandler(#p, m, __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT; }
#else
#	define F_ASSERT(p)				{;}
#	define F_ASSERT2(p, m)			{;}
#endif

#define F_ASSERT_STATIC(p)			typedef int _staticassert_test[p?1:-1]
#define F_ASSERT_ONCE(p)			if(!(p)) { static bool bBreak=true; if(bBreak) { bBreak=false; F_ASSERT(p); } }
#define F_ASSERT2_ONCE(p, m)		if(!(p)) { static bool bBreak=true; if(bBreak) { bBreak=false; F_ASSERT2(p, Mess); } }

// Verify
#define F_VERIFY(p)					( (p) ? true : (FAssertHandler(#p, nullptr, __FILE__, __FUNCTION__, __LINE__), F_BREAKPOINT, false) )

// Run-time errors
#define F_ERROR_OUTOFMEMORY			{ FTraceMessage("HALT: Out of memory at '%s'\n", __FUNCTION__); F_BREAKPOINT; }
#define F_ERROR_NOTIMPLEMENTED		{ FTraceMessage("HALT: '%s' not implemented\n", __FUNCTION__); F_BREAKPOINT; }
