// ----------------------------------------------------------------
// File: application_win.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstdio>

#include <framework/driver/base_win/windows_h_pre.h>
#include <Windows.h>
#include <framework/driver/base_win/windows_h_post.h>

#include <framework/app/application.h>

// ----------------------------------------------------------------
// Function:	OpenConsole
// Description:	Allocate a console window for the graphical application
// ----------------------------------------------------------------
bool FApplication::OpenConsole()
{
	if (m_bConsoleOpen)
		return true;

	if (!AllocConsole())
		return false;

	// Redirect stdout, stderr and stdin to the new console
	FILE* pDummy;
	freopen_s(&pDummy, "CONOUT$", "w", stdout);
	freopen_s(&pDummy, "CONOUT$", "w", stderr);
	freopen_s(&pDummy, "CONIN$", "r", stdin);

	m_bConsoleOpen = true;
	return true;
}

// ----------------------------------------------------------------
// Function:	CloseConsole
// Description:	Close and detach the console window
// ----------------------------------------------------------------
void FApplication::CloseConsole()
{
	if (!m_bConsoleOpen)
		return;

	fclose(stdin);
	fclose(stdout);
	fclose(stderr);
	FreeConsole();

	m_bConsoleOpen = false;
}
