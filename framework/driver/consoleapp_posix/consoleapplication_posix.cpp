// ----------------------------------------------------------------
// File: consoleapplication_posix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <unistd.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <framework/base/system/system.h>
#include <framework/app/consoleapplication.h>

#ifdef F_WITH_INPUTDRV_POSIX
	F_CLASS_LINK(FInputDriver_Posix);
#endif

struct
{
	FSystem* m_pSystem;
	int* m_pnColumns;
	int* m_pnRows;
} g_SignalData = {};

// ----------------------------------------------------------------
// Function:	ResizeCallback
// Description: N/A
// ----------------------------------------------------------------
static void ResizeCallback(int sig)
{
    winsize ws{};
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);

	*g_SignalData.m_pnColumns = ws.ws_col;
	*g_SignalData.m_pnRows = ws.ws_row;
	g_SignalData.m_pSystem->BroadcastMessage({ FSystemMessage::CONSOLE_SIZE_CHANGE, { ws.ws_col, ws.ws_row } });
}

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::PlatformInitialize()
{
	g_SignalData = { &GetSystem(), &m_nColumns, &m_nRows };

	// Initialize console size
	winsize ws{};
	ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);

	m_nColumns = ws.ws_col;
	m_nRows = ws.ws_row;

	// Setup resize signal
	signal(SIGWINCH, ResizeCallback);
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::PlatformFinalize()
{
	// Restore resize signal
	signal(SIGWINCH, SIG_DFL);

	g_SignalData = {};
}

// ----------------------------------------------------------------
// Function:	ShowCursor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::ShowCursor()
{
	printf("\033[?25h");
}

// ----------------------------------------------------------------
// Function:	HideCursor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::HideCursor()
{
	printf("\033[?25l");
}

// ----------------------------------------------------------------
// Function:	ResetCursor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::ResetCursor()
{
	printf("\033[0m");

	ShowCursor();
}

// ----------------------------------------------------------------
// Function:	ClearScreen
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::ClearScreen()
{
	SetCursorPosition(0, 0);
	printf("\033[2J");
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
	printf("\033[%iG", x+1);
}

// ----------------------------------------------------------------
// Function:	SetCursorPosition
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::SetCursorPosition(int x, int y)
{
	printf("\033[%i;%iH", y + 1, x + 1);
}

// ----------------------------------------------------------------
// Function:	SetCursorColor
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::SetCursorColor(FANSIColor Fore, FANSIColor Back)
{
	if (m_bColoredText)
	{
		const char* pForeColorCode = nullptr;
		const char* pBackColorCode = nullptr;

		switch (Fore)
		{
			case FANSIColor::BLACK:		pForeColorCode = "\033[0;30m"; break;
			case FANSIColor::DBLUE:		pForeColorCode = "\033[0;34m"; break;
			case FANSIColor::DGREEN:	pForeColorCode = "\033[0;32m"; break;
			case FANSIColor::DCYAN:		pForeColorCode = "\033[0;36m"; break;
			case FANSIColor::DRED:		pForeColorCode = "\033[0;31m"; break;
			case FANSIColor::DPURPLE:	pForeColorCode = "\033[0;35m"; break;
			case FANSIColor::DYELLOW:	pForeColorCode = "\033[0;33m"; break;
			case FANSIColor::DWHITE:	pForeColorCode = "\033[0;37m"; break;
			case FANSIColor::GRAY:		pForeColorCode = "\033[1;30m"; break;
			case FANSIColor::BLUE:		pForeColorCode = "\033[1;34m"; break;
			case FANSIColor::GREEN:		pForeColorCode = "\033[1;32m"; break;
			case FANSIColor::CYAN:		pForeColorCode = "\033[1;36m"; break;
			case FANSIColor::RED:		pForeColorCode = "\033[1;31m"; break;
			case FANSIColor::PURPLE:	pForeColorCode = "\033[1;35m"; break;
			case FANSIColor::YELLOW:	pForeColorCode = "\033[1;33m"; break;
			case FANSIColor::WHITE:		pForeColorCode = "\033[1;37m"; break;
		}

		switch (Back)
		{
			case FANSIColor::BLACK:		pBackColorCode = "\033[0;40m"; break;
			case FANSIColor::DBLUE:		pBackColorCode = "\033[0;44m"; break;
			case FANSIColor::DGREEN:	pBackColorCode = "\033[0;42m"; break;
			case FANSIColor::DCYAN:		pBackColorCode = "\033[0;46m"; break;
			case FANSIColor::DRED:		pBackColorCode = "\033[0;41m"; break;
			case FANSIColor::DPURPLE:	pBackColorCode = "\033[0;45m"; break;
			case FANSIColor::DYELLOW:	pBackColorCode = "\033[0;43m"; break;
			case FANSIColor::DWHITE:	pBackColorCode = "\033[0;47m"; break;
			case FANSIColor::GRAY:		pBackColorCode = "\033[1;40m"; break;
			case FANSIColor::BLUE:		pBackColorCode = "\033[1;44m"; break;
			case FANSIColor::GREEN:		pBackColorCode = "\033[1;42m"; break;
			case FANSIColor::CYAN:		pBackColorCode = "\033[1;46m"; break;
			case FANSIColor::RED:		pBackColorCode = "\033[1;41m"; break;
			case FANSIColor::PURPLE:	pBackColorCode = "\033[1;45m"; break;
			case FANSIColor::YELLOW:	pBackColorCode = "\033[1;43m"; break;
			case FANSIColor::WHITE:		pBackColorCode = "\033[1;47m"; break;
		}

		printf("%s", pBackColorCode);
		printf("%s", pForeColorCode);
	}
}
