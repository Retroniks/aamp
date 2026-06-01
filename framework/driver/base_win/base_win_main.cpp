// ----------------------------------------------------------------
// File: base_win_main.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <cstdlib>
#include <framework/base/system/system.h>
#include <framework/base/log/log.h>

#include "windows_h_pre.h"
#include <Windows.h>
#include "windows_h_post.h"

// ----------------------------------------------------------------
// Function:	LogProcessStartupInfo
// Description:	N/A
// ----------------------------------------------------------------
F_NOINLINE static void LogProcessStartupInfo(const char* pCommandLine)
{
	TCHAR aWorkingDirectory[MAX_PATH]{};
	GetCurrentDirectory(MAX_PATH, aWorkingDirectory);

	FLog::Info("Process command line: '%s'", pCommandLine);
	FLog::Info("Process working directory: '%s'", aWorkingDirectory);
}

// ----------------------------------------------------------------
// Function:	WinMain
// Description:	N/A
// ----------------------------------------------------------------
int WINAPI WinMain(__in HINSTANCE /*hInstance*/, __in_opt HINSTANCE /*hPrevInstance*/, __in LPSTR lpCmdLine, __in int /*nShowCmd*/)
{
	LogProcessStartupInfo(lpCmdLine);

	extern int main(int nArgs, const char** ppArgs);
	return main(__argc, (const char**)__argv);
}

#endif
