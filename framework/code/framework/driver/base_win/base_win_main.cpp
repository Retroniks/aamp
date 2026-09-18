// ----------------------------------------------------------------
// File: base_win_main.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <cstdlib>
#include "windows_h_pre.h"
#include <Windows.h>
#include "windows_h_post.h"

// ----------------------------------------------------------------
// Function:	WinMain
// Description:	N/A
// ----------------------------------------------------------------
int WINAPI WinMain(__in HINSTANCE /*hInstance*/, __in_opt HINSTANCE /*hPrevInstance*/, __in LPSTR /*lpCmdLine*/, __in int /*nShowCmd*/)
{
	extern int main(int nArgs, const char** ppArgs);
	return main(__argc, (const char**)__argv);
}

#endif
