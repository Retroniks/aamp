// ----------------------------------------------------------------
// File: consoleapplication_win.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstdio>

#include <framework/driver/base_win/windows_h_pre.h>
#include <windows.h>
#include <framework/driver/base_win/windows_h_post.h>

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
	const HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
	if (hStdOut == INVALID_HANDLE_VALUE)
		return;

	CONSOLE_SCREEN_BUFFER_INFO Info;
	if (!GetConsoleScreenBufferInfo(hStdOut, &Info))
		return;

	// Initialize console size
	m_nColumns = Info.srWindow.Right - Info.srWindow.Left + 1;
	m_nRows = Info.srWindow.Bottom - Info.srWindow.Top + 1;
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::PlatformFinalize()
{
}

// ----------------------------------------------------------------
// Function:	ShowCursor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::ShowCursor()
{
	CONSOLE_CURSOR_INFO CursorInfo;
	GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);

	CursorInfo.bVisible = true;
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);
}

// ----------------------------------------------------------------
// Function:	HideCursor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::HideCursor()
{
	CONSOLE_CURSOR_INFO CursorInfo;
	GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);

	CursorInfo.bVisible = false;
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &CursorInfo);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::ResetCursor()
{
	SetCursorColor(FANSIColor::DWHITE, FANSIColor::BLACK);
	ShowCursor();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::ClearScreen()
{
	COORD coordScreen = { 0, 0 };
	DWORD cCharsWritten;
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	DWORD dwConSize;
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

	GetConsoleScreenBufferInfo(hConsole, &csbi);
	dwConSize = csbi.dwSize.X * csbi.dwSize.Y;
	FillConsoleOutputCharacter(hConsole, TEXT(' '), dwConSize, coordScreen, &cCharsWritten);
	GetConsoleScreenBufferInfo(hConsole, &csbi);
	FillConsoleOutputAttribute(hConsole, csbi.wAttributes, dwConSize, coordScreen, &cCharsWritten);
	SetConsoleCursorPosition(hConsole, coordScreen);
}

// ----------------------------------------------------------------
// Function:	Flush
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::Flush()
{
	fflush(stdout);
}

// ----------------------------------------------------------------
// Function:	SetCursorColumn
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::SetCursorColumn(int x)
{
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
void FConsoleApplication::SetCursorPosition(int x, int y)
{
	COORD point;
	point.X = SHORT(x);
	point.Y = SHORT(y);
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), point);
}

// ----------------------------------------------------------------
// Function:	SetCursorColor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::SetCursorColor(FANSIColor ForeColor, FANSIColor BackColor)
{
	if (m_bColoredText)
	{
		const uint Fore = uint(ForeColor);
		const uint Back = uint(BackColor);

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

		SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), BackFlags | ForeFlags);
	}
}
