// ----------------------------------------------------------------
// File: base_win_crashhandler.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <atomic>
#include <cstdlib>
#include <framework/base/log/log.h>
#include <framework/base/platform/platform.h>

#include "windows_h_pre.h"
#include <Windows.h>
#include <DbgHelp.h>
#include "windows_h_post.h"

static constexpr int MAX_FRAMES = 32;
static constexpr int MAX_NAME_LENGTH = 256;
static std::atomic<bool> g_bCrashDumpWritten = false;

// ----------------------------------------------------------------
// Function:	WriteMiniDump
// Description:	Write a compact crash dump beside the executable
// ----------------------------------------------------------------
static void WriteMiniDump(EXCEPTION_POINTERS* pExceptionInfo)
{
	char aFilename[MAX_PATH] = {};
	const DWORD FilenameLength = GetModuleFileNameA(nullptr, aFilename, DWORD(sizeof(aFilename)));
	if (FilenameLength == 0 || FilenameLength >= sizeof(aFilename) - 4)
	{
		FLog::Print("[CrashHandler] Failed to create minidump filename\n");
		return;
	}

	int iExtension = -1;
	for (int i = 0; aFilename[i] != '\0'; i++)
	{
		if (aFilename[i] == '\\' || aFilename[i] == '/')
			iExtension = -1;
		else if (aFilename[i] == '.')
			iExtension = i;
	}
	if (iExtension == -1)
	{
		FLog::Print("[CrashHandler] Failed to find executable extension for minidump\n");
		return;
	}

	aFilename[iExtension + 1] = 'd';
	aFilename[iExtension + 2] = 'm';
	aFilename[iExtension + 3] = 'p';

	const HANDLE hFile = CreateFileA(aFilename, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		FLog::Print("[CrashHandler] Failed to create minidump file (error=%lu)\n", GetLastError());
		return;
	}

	MINIDUMP_EXCEPTION_INFORMATION ExceptionInfo{};
	ExceptionInfo.ThreadId = GetCurrentThreadId();
	ExceptionInfo.ExceptionPointers = pExceptionInfo;
	ExceptionInfo.ClientPointers = FALSE;

	const MINIDUMP_TYPE DumpType = MINIDUMP_TYPE(MiniDumpNormal | MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules | MiniDumpWithDataSegs | MiniDumpWithIndirectlyReferencedMemory);
	const bool bWritten = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hFile, DumpType, &ExceptionInfo, nullptr, nullptr) != FALSE;
	const DWORD Error = bWritten ? 0 : GetLastError();
	CloseHandle(hFile);

	if (bWritten)
		FLog::Print("[CrashHandler] Minidump written to %s\n", aFilename);
	else
		FLog::Print("[CrashHandler] Failed to write minidump (error=%lu)\n", Error);
}

// ----------------------------------------------------------------
// Function:	TryWriteMiniDump
// Description:	Write one dump when an access violation first reaches a crash handler
// ----------------------------------------------------------------
static void TryWriteMiniDump(EXCEPTION_POINTERS* pExceptionInfo)
{
	if (!g_bCrashDumpWritten.exchange(true, std::memory_order_relaxed))
		WriteMiniDump(pExceptionInfo);
}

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
	WriteMiniDump(pExceptionInfo);
	FLog::Print("[CrashHandler] Unhandled exception 0x%08X - callstack:\n", pExceptionInfo->ExceptionRecord->ExceptionCode);
	PrintCallstack(pExceptionInfo->ContextRecord);
	FLog::Error("[CrashHandler] Process is aborting");
	std::abort();
	return EXCEPTION_CONTINUE_SEARCH;
}

// ----------------------------------------------------------------
// Function:	VectoredExceptionCallback
// Description:	Capture access violations before third-party filters can replace ours
// ----------------------------------------------------------------
static LONG WINAPI VectoredExceptionCallback(EXCEPTION_POINTERS* pExceptionInfo)
{
	// Tested per exception so that attaching to a running process leaves the crash for the debugger
	if (FPlatform::IsDebuggerPresent())
		return EXCEPTION_CONTINUE_SEARCH;

	if (pExceptionInfo->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
		TryWriteMiniDump(pExceptionInfo);

	return EXCEPTION_CONTINUE_SEARCH;
}

// ----------------------------------------------------------------
// Function:	InstallCrashHandler
// Description:	Installs the unhandled exception crash handler
// ----------------------------------------------------------------
void InstallCrashHandler()
{
	AddVectoredExceptionHandler(1, VectoredExceptionCallback);
	SetUnhandledExceptionFilter(UnhandledExceptionCallback);
}

#endif
