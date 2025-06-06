// ----------------------------------------------------------------
// File: consoleapplication_win.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/app/consoleapplication.h>

#ifdef F_WITH_INPUTDRV_WINCONSOLE
	F_CLASS_LINK(FInputDriver_WinConsole);
#endif

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::PlatformInitialize()
{
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::PlatformFinalize()
{
}
