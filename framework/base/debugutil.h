// ----------------------------------------------------------------
// File: debugutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_DEBUGUTIL
#define FRAMEWORK_DEBUGUTIL

// DebugBreak
#if defined(COMPILER_CL)
	#define DebugBreak() __debugbreak();
#else
	#define DebugBreak() *((int*)0x0) = 0;
#endif

// Assert
#ifndef CONF_FINAL
	void AssertMessage(const char *pStatementString, const char *pFile, int Line);
	#define Assert(s) if((s) == false) { AssertMessage(#s, __FILE__, __LINE__); DebugBreak() }
#else
	#define Assert(s)
#endif

namespace NFramework
{
	void DebugOutput(const char *); // Function to write output to the debugger (if not stdout)
}

#endif
