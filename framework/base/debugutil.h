// ----------------------------------------------------------------
// File: debugutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BASE_INCLUDE
#error "Included via base.h"
#endif

// Breakpoint
#if defined COMPILER_CL
	#define FW_BREAKPOINT() __debugbreak()
#else
	#define FW_BREAKPOINT() *((int*)0x0) = 0
#endif

// Assert
#define FW_VERIFY(s)				if(s) {} else FW_BREAKPOINT()

#ifdef FW_ASSERTS
	void AssertMessage(const char *pStatement, const char *pMessage, const char *pFile, int Line);

	#define FW_ASSERT(s)			if(s) {} else { AssertMessage(#s, "No message", __FILE__, __LINE__); FW_BREAKPOINT(); }
	#define FW_ASSERT_MSG(s, m)		if(s) {} else { AssertMessage(#s, m, __FILE__, __LINE__); FW_BREAKPOINT(); }
#else
	#define FW_ASSERT(s)			;
	#define FW_ASSERT_MSG(s, m)		;
#endif

namespace NFramework
{
	void DebugOutput(const char *); // Function to write output to the debugger (if not stdout)
}
