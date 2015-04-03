// ----------------------------------------------------------------
// File: unittester.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include <framework/terminal/terminalutil.h>
#include "unittester.h"

FUnitTester::LUnitTest FUnitTester::ms_aUnitTests[MAX_UNITTESTS];
int FUnitTester::ms_nUnitTests = 0;

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FUnitTester::Register(const char* pName, FUnitTestFunc pfnUnitTest)
{
	F_ASSERT(ms_nUnitTests < MAX_UNITTESTS);
	
	LUnitTest UnitTest;
	UnitTest.m_pName = pName;
	UnitTest.m_pfnRun = pfnUnitTest;
	ms_aUnitTests[ms_nUnitTests++] = UnitTest;
}

// ----------------------------------------------------------------
// Function:	Run
// Description: N/A
// ----------------------------------------------------------------
bool FUnitTester::Run()
{
	FLog::Print("Platform: %s\n\n", FSystem::GetInstance().GetInfo().m_PlatformString.GetPtr());

	int nFailed = 0;

	for (int i = 0; i < ms_nUnitTests; i++)
	{
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FLog::Print("Running Unit Test: ");
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		FLog::Print("%s", ms_aUnitTests[i].m_pName);

		// Run test
		const int ReturnCode = ms_aUnitTests[i].m_pfnRun();

		FTerminalUtil::SetCursorColumn(40);
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FLog::Print("[");

		if (ReturnCode == 0)
		{
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
			FLog::Print("PASSED");
		}
		else
		{
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
			FLog::Print("FAILED");
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
			FLog::Print(" - error code ");
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
			FLog::Print("%i", ReturnCode);

			nFailed++;
		}

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FLog::Print("]\n");
	}

	FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
	FLog::Print("\n======== %i passed, %i failed ========\n", ms_nUnitTests - nFailed, nFailed);

	return nFailed == 0;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int, const char**)
{
	return FUnitTester::Run() ? 0 : 1;
}
