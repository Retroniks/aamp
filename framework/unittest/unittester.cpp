// ----------------------------------------------------------------
// File: unittester.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/app/commandline.h>
#include <framework/base/system/system.h>
#include "unittester.h"

enum
{
	F_UNITTEST_SWITCH_NOCOLORS
};

const FCommandLine::LSwitchDeclaration g_SwitchDecls[] =
{
	{ 0, "no-colors", "Disable colored output", 0 },
};

const FCommandLine::LDeclaration g_CommandLineDecl =
{
	nullptr, 0,
	g_SwitchDecls, F_STATICARRAYLENGTH(g_SwitchDecls)
};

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
	FLog::Print("Platform: %s\n", FSystem::GetInstance().GetInfo().m_PlatformString.GetPtr());
	FLog::Print("Defines used: %s\n", FSystem::GetInstance().GetInfo().m_DefinesUsed.GetPtr());
	FLog::Print("Number of threads: %i\n\n", FSystem::GetInstance().GetInfo().m_nHardwareThreads);

	int nFailed = 0;
	int LongestName = 0;

	for (int i = 0; i < ms_nUnitTests; i++)
	{
		const int Length = FStringTools::Length(ms_aUnitTests[i].m_pName);
		LongestName = FMax(Length, LongestName);
	}

	for (int i = 0; i < ms_nUnitTests; i++)
	{
		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("Running Unit Test: ");
		SetCursorColor(FAnsiColor::WHITE);
		FLog::Print("%s", ms_aUnitTests[i].m_pName);

		// Run test
		const int ReturnCode = ms_aUnitTests[i].m_pfnRun();

		SetCursorColumn(19 + LongestName);
		SetCursorColor(FAnsiColor::DWHITE);

		FLog::Print(" [");

		if (ReturnCode == 0)
		{
			SetCursorColor(FAnsiColor::GREEN);
			FLog::Print("PASS");
		}
		else
		{
			SetCursorColor(FAnsiColor::RED);
			FLog::Print("FAIL");
			SetCursorColor(FAnsiColor::DWHITE);
			FLog::Print(" - error code ");
			SetCursorColor(FAnsiColor::WHITE);
			FLog::Print("%i", ReturnCode);

			nFailed++;
		}

		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("]\n");
	}

	// Print summary
	if (nFailed > 0)
		SetCursorColor(FAnsiColor::RED);
	else
		SetCursorColor(FAnsiColor::DWHITE);

	FLog::Print("\n======== %i passed, %i failed ========\n\n", ms_nUnitTests - nFailed, nFailed);

	if (FSystem::IsDebuggerPresent())
		FSystem::ThreadSleep(2.0);

	return nFailed == 0;
}

// ----------------------------------------------------------------
// Function:	Main
// Description: N/A
// ----------------------------------------------------------------
int FUnitTester::Main(int nArgs, const char** ppArgs)
{
	FCommandLine CommandLine;
	if (CommandLine.Parse(nArgs, ppArgs, g_CommandLineDecl) == false)
		return 1;

	SetColoredText(CommandLine.GetSwitch(F_UNITTEST_SWITCH_NOCOLORS) == false);

	Run();

	return 0;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	static FUnitTester UnitTester;
	return UnitTester.Main(nArgs, ppArgs);
}
