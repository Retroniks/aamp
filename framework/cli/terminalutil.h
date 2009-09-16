// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: terminalutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_TERMINALUTIL
#define FRAMEWORK_TERMINALUTIL

#include <framework/base/base.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTerminalUtil
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTerminalUtil
	{
	public:
		enum EColor
		{
			COLOR_BLACK,
			COLOR_DBLUE,
			COLOR_DGREEN,
			COLOR_DCYAN,
			COLOR_DRED,
			COLOR_DPURPLE,
			COLOR_DYELLOW,
			COLOR_DWHITE,
			COLOR_GRAY,
			COLOR_BLUE,
			COLOR_GREEN,
			COLOR_CYAN,
			COLOR_RED,
			COLOR_PURPLE,
			COLOR_YELLOW,
			COLOR_WHITE
		};

		static void Reset();
		static void Clear();
		static void Flush();

		static void ShowCursor();
		static void HideCursor();

		static void SetCursorColumn(int x);
		static void SetCursorPosition(int x, int y);
		static void SetColor(EColor Fore, EColor Back = COLOR_BLACK);
	};
}

#endif
