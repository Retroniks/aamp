// ----------------------------------------------------------------
// File: base_win_crashhandler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <cstdlib>
#include <framework/base/log/log.h>

#include "windows_h_pre.h"
#include <Windows.h>
#include <DbgHelp.h>
#include "windows_h_post.h"

static constexpr int MAX_FRAMES = 32;
static constexpr int MAX_NAME_LENGTH = 256;

// ----------------------------------------------------------------
// Function:	PrintCallstack
// Description:	Walks and prints the callstack from an exception context
// ----------------------------------------------------------------
static void PrintCallstack(CONTEXT* pContext)
{
	const HANDLE hProcess = GetCurrentProcess();
	const HANDLE hThread = GetCurrentThread();

	SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
	SymInitialize(hProcess, nullptr, TRUE);

	STACKFRAME64 Frame = {};
	Frame.AddrPC.Offset = pContext->Rip;
	Frame.AddrPC.Mode = AddrModeFlat;
	Frame.AddrFrame.Offset = pContext->Rbp;
	Frame.AddrFrame.Mode = AddrModeFlat;
	Frame.AddrStack.Offset = pContext->Rsp;
	Frame.AddrStack.Mode = AddrModeFlat;

	char aSymbolBuffer[sizeof(SYMBOL_INFO) + MAX_NAME_LENGTH];
	SYMBOL_INFO* pSymbol = (SYMBOL_INFO*)aSymbolBuffer;
	pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
	pSymbol->MaxNameLen = MAX_NAME_LENGTH - 1;

	CONTEXT ContextCopy = *pContext;

	for (int i = 0; i < MAX_FRAMES; i++)
	{
		if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, hProcess, hThread, &Frame, &ContextCopy, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr))
			break;

		if (Frame.AddrPC.Offset == 0)
			break;

		const char* pName = "???";
		if (SymFromAddr(hProcess, Frame.AddrPC.Offset, nullptr, pSymbol))
			pName = pSymbol->Name;

		FLog::Print("  %2d: %s\n", i, pName);
	}
}

// ----------------------------------------------------------------
// Function:	UnhandledExceptionCallback
// Description:	Prints the callstack and aborts on unhandled exceptions
// ----------------------------------------------------------------
static LONG WINAPI UnhandledExceptionCallback(EXCEPTION_POINTERS* pExceptionInfo)
{
	FLog::Print("[Crash] Unhandled exception 0x%08X - callstack:\n", pExceptionInfo->ExceptionRecord->ExceptionCode);
	PrintCallstack(pExceptionInfo->ContextRecord);
	FLog::Error("[Crash] Process is aborting");
	std::abort();
	return EXCEPTION_CONTINUE_SEARCH;
}

// ----------------------------------------------------------------
// Function:	InstallCrashHandler
// Description:	Installs the unhandled exception crash handler
// ----------------------------------------------------------------
void InstallCrashHandler()
{
	SetUnhandledExceptionFilter(UnhandledExceptionCallback);
}

#endif
