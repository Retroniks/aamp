// ----------------------------------------------------------------
// File: terminalutil_win.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#include <framework/driver/base_win/windows_h_pre.h>
#include <windows.h>
#include <framework/driver/base_win/windows_h_post.h>

#include <stdio.h>
#include "terminalutil.h"

bool FTerminalUtil::ms_bEnabled = true;

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::Reset()
{
	if (!ms_bEnabled)
		return;

	SetColor(COLOR_DWHITE, COLOR_BLACK);
	ShowCursor();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::Clear()
{
	if (!ms_bEnabled)
		return;

	COORD coordScreen = { 0, 0 };
	DWORD cCharsWritten;
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	DWORD dwConSize;
	HANDLE hConsole = GetStdHandle( STD_OUTPUT_HANDLE );

	GetConsoleScreenBufferInfo( hConsole, &csbi );
	dwConSize = csbi.dwSize.X * csbi.dwSize.Y;
	FillConsoleOutputCharacter( hConsole, TEXT(' '), dwConSize, coordScreen, &cCharsWritten );
	GetConsoleScreenBufferInfo( hConsole, &csbi );
	FillConsoleOutputAttribute( hConsole, csbi.wAttributes, dwConSize, coordScreen, &cCharsWritten );
	SetConsoleCursorPosition( hConsole, coordScreen );
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::Flush()
{
	fflush(stdout);
}

// ----------------------------------------------------------------
// Function:	ShowCursor
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::ShowCursor()
{
	if (!ms_bEnabled)
		return;

	CONSOLE_CURSOR_INFO CursorInfo;
	GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);

	CursorInfo.bVisible = true;
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);
}

// ----------------------------------------------------------------
// Function:	HideCursor
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::HideCursor()
{
	if (!ms_bEnabled)
		return;

	CONSOLE_CURSOR_INFO CursorInfo;
	GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);

	CursorInfo.bVisible = false;
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);
}

// ----------------------------------------------------------------
// Function:	SetEnabled
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::SetEnabled(bool bEnabled)
{
	ms_bEnabled = bEnabled;
}

// ----------------------------------------------------------------
// Function:	SetCursorColumn
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::SetCursorColumn(int x)
{
	if (!ms_bEnabled)
		return;

	CONSOLE_SCREEN_BUFFER_INFO info;
	GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);

	COORD point;
	point.X = SHORT(x);
	point.Y = info.dwCursorPosition.Y;
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), point);
}

// ----------------------------------------------------------------
// Function:	SetCursorPosition
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::SetCursorPosition(int x, int y)
{
	if (!ms_bEnabled)
		return;

	COORD point;
	point.X = SHORT(x);
	point.Y = SHORT(y);
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), point);
}

// ----------------------------------------------------------------
// Function:	SetColor
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::SetColor(LColor Fore, LColor Back)
{
	if (!ms_bEnabled)
		return;

	WORD BackFlags = 0;
	if (Back & 0x1) BackFlags |= BACKGROUND_BLUE;
	if (Back & 0x2) BackFlags |= BACKGROUND_GREEN;
	if (Back & 0x4) BackFlags |= BACKGROUND_RED;
	if (Back & 0x8) BackFlags |= BACKGROUND_INTENSITY;

	WORD ForeFlags = 0;
	if (Fore & 0x1) ForeFlags |= FOREGROUND_BLUE;
	if (Fore & 0x2) ForeFlags |= FOREGROUND_GREEN;
	if (Fore & 0x4) ForeFlags |= FOREGROUND_RED;
	if (Fore & 0x8) ForeFlags |= FOREGROUND_INTENSITY;

	SetConsoleTextAttribute( GetStdHandle(STD_OUTPUT_HANDLE), BackFlags | ForeFlags );
}

#endif
