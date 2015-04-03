// ----------------------------------------------------------------
// File: terminalutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FTerminalUtil
// Description: N/A
// ----------------------------------------------------------------
class FTerminalUtil
{
public:
	enum LColor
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

	static void SetEnabled(bool bEnabled);
	static void SetCursorColumn(int x);
	static void SetCursorPosition(int x, int y);
	static void SetColor(LColor Fore, LColor Back = COLOR_BLACK);

private:
	static bool ms_bEnabled;
};
