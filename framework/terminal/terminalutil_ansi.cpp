// ----------------------------------------------------------------
// File: terminalutil_ansi.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_NIX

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

	printf("\033[0m");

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

	SetCursorPosition(0, 0);
	printf("\033[2J");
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

	printf("\033[?25h");
}

// ----------------------------------------------------------------
// Function:	HideCursor
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::HideCursor()
{
	if (!ms_bEnabled)
		return;

	printf("\033[?25l");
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

	printf("\033[%iG", x+1);
}

// ----------------------------------------------------------------
// Function:	SetCursorPosition
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::SetCursorPosition(int x, int y)
{
	if (!ms_bEnabled)
		return;

	printf("\033[%i;%iH", y + 1, x + 1);
}

// ----------------------------------------------------------------
// Function:	SetColor
// Description: N/A
// ----------------------------------------------------------------
void FTerminalUtil::SetColor(LColor Fore, LColor Back)
{
	if (!ms_bEnabled)
		return;

	const char* pForeColorCode = nullptr;
	const char* pBackColorCode = nullptr;

	switch (Fore)
	{
		case COLOR_BLACK:	pForeColorCode = "\033[0;30m"; break;
		case COLOR_DBLUE:	pForeColorCode = "\033[0;34m"; break;
		case COLOR_DGREEN:	pForeColorCode = "\033[0;32m"; break;
		case COLOR_DCYAN:	pForeColorCode = "\033[0;36m"; break;
		case COLOR_DRED:	pForeColorCode = "\033[0;31m"; break;
		case COLOR_DPURPLE:	pForeColorCode = "\033[0;35m"; break;
		case COLOR_DYELLOW:	pForeColorCode = "\033[0;33m"; break;
		case COLOR_DWHITE:	pForeColorCode = "\033[0;37m"; break;
		case COLOR_GRAY:	pForeColorCode = "\033[1;30m"; break;
		case COLOR_BLUE:	pForeColorCode = "\033[1;34m"; break;
		case COLOR_GREEN:	pForeColorCode = "\033[1;32m"; break;
		case COLOR_CYAN:	pForeColorCode = "\033[1;36m"; break;
		case COLOR_RED:		pForeColorCode = "\033[1;31m"; break;
		case COLOR_PURPLE:	pForeColorCode = "\033[1;35m"; break;
		case COLOR_YELLOW:	pForeColorCode = "\033[1;33m"; break;
		case COLOR_WHITE:	pForeColorCode = "\033[1;37m"; break;
	}

	switch (Back)
	{
		case COLOR_BLACK:	pBackColorCode = "\033[0;40m"; break;
		case COLOR_DBLUE:	pBackColorCode = "\033[0;44m"; break;
		case COLOR_DGREEN:	pBackColorCode = "\033[0;42m"; break;
		case COLOR_DCYAN:	pBackColorCode = "\033[0;46m"; break;
		case COLOR_DRED:	pBackColorCode = "\033[0;41m"; break;
		case COLOR_DPURPLE:	pBackColorCode = "\033[0;45m"; break;
		case COLOR_DYELLOW:	pBackColorCode = "\033[0;43m"; break;
		case COLOR_DWHITE:	pBackColorCode = "\033[0;47m"; break;
		case COLOR_GRAY:	pBackColorCode = "\033[1;40m"; break;
		case COLOR_BLUE:	pBackColorCode = "\033[1;44m"; break;
		case COLOR_GREEN:	pBackColorCode = "\033[1;42m"; break;
		case COLOR_CYAN:	pBackColorCode = "\033[1;46m"; break;
		case COLOR_RED:		pBackColorCode = "\033[1;41m"; break;
		case COLOR_PURPLE:	pBackColorCode = "\033[1;45m"; break;
		case COLOR_YELLOW:	pBackColorCode = "\033[1;43m"; break;
		case COLOR_WHITE:	pBackColorCode = "\033[1;47m"; break;
	}

	printf("%s", pBackColorCode);
	printf("%s", pForeColorCode);
}

#endif
