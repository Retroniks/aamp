// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: debugutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASE_INCLUDE
#error "Included from base.h only"
#endif

// Breakpoint
#if defined D_COMPILER_CL
	#define F_BREAKPOINT()			__debugbreak()
#else
	#define F_BREAKPOINT()			*((int*)0x0) = 0
#endif

// Assert
#ifdef D_ASSERT
	void AssertMessage(const char *pStatement, const char *pMessage, const char *pFile, const char *pFunc, int Line);

	#define F_ASSERT(s)			if(s) {} else { AssertMessage(#s, "No message", __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT(); }
	#define F_ASSERT2(s, m)		if(s) {} else { AssertMessage(#s, m, __FILE__, __FUNCTION__, __LINE__); F_BREAKPOINT(); }
#else
	#define F_ASSERT(s)			;
	#define F_ASSERT2(s, m)		;
#endif
