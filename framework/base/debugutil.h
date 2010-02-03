// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: debugutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASEINCLUDE
#error "Included from base.h only"
#endif

// Breakpoint
#if defined F_COMPILER_CL
	#define F_BREAKPOINT			__debugbreak()
#else
	#define F_BREAKPOINT			*((int*)0x0) = 0
#endif

// Assert
#ifdef F_ENABLE_ASSERT
	void AssertMessage(const char *pStatement, const char *pMessage, const char *pFile, const char *pFunc, int Line);

	#define F_ASSERT(p)			if(p) {} else { AssertMessage(#p, "No message", __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT; }
	#define F_ASSERT2(p, m)		if(p) {} else { AssertMessage(#p, m, __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT; }
#else
	#define F_ASSERT(p)			;
	#define F_ASSERT2(p, m)		;
#endif

// Static Assert
#ifdef F_ENABLE_ASSERT
	#define F_STATICASSERT(p)	typedef int _staticassert_test[p?1:-1] 
#else
	#define F_STATICASSERT(p)	;
#endif
