// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: debugutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASEINCLUDE
#	error "Included from base.h only"
#endif

//
// Breakpoint
//
#if defined F_COMPILER_CL
#	define F_BREAKPOINT				__debugbreak()
#elif defined F_COMPILER_GCC
#	define F_BREAKPOINT				__builtin_trap()
#else
#	error "F_BREAKPOINT not defined for this compiler"
#endif

//
// Assert
//
#ifdef F_ENABLE_ASSERT
	void FAssertMessage(const char* pStatement, const char* pMessage, const char* pFile, const char* pFunc, int Line);

#	define F_ASSERT(p)				if(p) {} else { FAssertMessage(#p, 0x0, __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT; }
#	define F_ASSERT2(p, m)			if(p) {} else { FAssertMessage(#p, m, __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT; }
#else
#	define F_ASSERT(p)				;
#	define F_ASSERT2(p, m)			;
#endif

//
// Static Assert
//
#ifdef F_ENABLE_ASSERT
#	define F_STATICASSERT(p)		typedef int _staticassert_test[p?1:-1]
#else
#	define F_STATICASSERT(p)		;
#endif

//
// Run-time errors
//
#define F_ERROR_OUTOFMEMORY			{ FSystem::Trace("HALT: Out of memory at '%s'\n", __FUNCTION__); F_BREAKPOINT; }
#define F_ERROR_NOTIMPLEMENTED		{ FSystem::Trace("HALT: '%s' not implemented\n", __FUNCTION__); F_BREAKPOINT; }
