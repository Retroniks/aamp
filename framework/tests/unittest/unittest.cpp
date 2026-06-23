// ----------------------------------------------------------------
// File: unittest.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/text/commandline.h>
#include <framework/base/system/system.h>
#include "unittest.h"

enum
{
	F_UNITTEST_SWITCH_NOCOLORS
};

// Switch declarations
const FCommandLine::LSwitchDeclaration g_SwitchDecls[] =
{
	{ 0, "no-colors", "Disable colored output", 0 },
};

// Command line declaration
const FCommandLine::LDeclaration g_CommandLineDecl =
{
	nullptr, 0,
	g_SwitchDecls, F_ARRAY_LENGTH(g_SwitchDecls)
};

// Static member initialization
int FUnitTestApplication::ms_nUnitTests = 0;
FUnitTestApplication::LUnitTest FUnitTestApplication::ms_aUnitTests[MAX_UNITTESTS];

// ----------------------------------------------------------------
// Function:	Register
// Description:	N/A
// ----------------------------------------------------------------
void FUnitTestApplication::Register(const char* pSuite, const char* pName, FUnitTestFunc pfnUnitTest)
{
	F_ASSERT(ms_nUnitTests < MAX_UNITTESTS);

	LUnitTest UnitTest;
	UnitTest.m_pSuite = pSuite;
	UnitTest.m_pName = pName;
	UnitTest.m_pfnRun = pfnUnitTest;
	ms_aUnitTests[ms_nUnitTests++] = UnitTest;
}

// ----------------------------------------------------------------
// Function:	RunAll
// Description:	N/A
// ----------------------------------------------------------------
bool FUnitTestApplication::RunAll()
{
	FLog::Print("Platform: %s\n", FSystem::GetInstance().GetInfo().m_PlatformString.GetPtr());
	FLog::Print("Defines used: %s\n", FSystem::GetInstance().GetInfo().m_DefinesUsed.GetPtr());
	FLog::Print("Number of threads: %i\n\n", FSystem::GetInstance().GetInfo().m_nHardwareThreads);

	int nPassed = 0;
	int nFailed = 0;
	int LongestSuite = 0;

	for (int i = 0; i < ms_nUnitTests; i++)
	{
		const int Length = FStringTools::Length(ms_aUnitTests[i].m_pSuite);
		LongestSuite = FMax(Length, LongestSuite);
	}

	const int ResultColumn = 19 + LongestSuite;

	int i = 0;
	while (i < ms_nUnitTests)
	{
		const LUnitTest& rFirst = ms_aUnitTests[i];

		if (rFirst.m_pName == nullptr)
		{
			// Standalone test — same output as before
			SetCursorColor(FAnsiColor::DWHITE);
			FLog::Print("Running Unit Test: ");
			SetCursorColor(FAnsiColor::WHITE);
			FLog::Print("%s", rFirst.m_pSuite);

			const int ReturnCode = rFirst.m_pfnRun();

			SetCursorColor(FAnsiColor::DWHITE);
			SetCursorColumn(ResultColumn);
			FLog::Print(" [");

			if (ReturnCode == 0)
			{
				SetCursorColor(FAnsiColor::GREEN);
				FLog::Print("PASS");
				nPassed++;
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
			i++;
		}
		else
		{
			// Collect all consecutive tests belonging to this suite
			const char* const pSuite = rFirst.m_pSuite;
			const int iSuiteStart = i;

			while (i < ms_nUnitTests && ms_aUnitTests[i].m_pName != nullptr && FStringTools::Compare(ms_aUnitTests[i].m_pSuite, pSuite) == 0)
				i++;

			const int iSuiteEnd = i;
			const int nSuiteTests = iSuiteEnd - iSuiteStart;

			// Run all sub-tests and collect results
			int* aReturnCodes = new int[nSuiteTests];
			int nSuiteFailed = 0;

			for (int j = 0; j < nSuiteTests; j++)
			{
				aReturnCodes[j] = ms_aUnitTests[iSuiteStart + j].m_pfnRun();
				if (aReturnCodes[j] != 0)
					nSuiteFailed++;
			}

			// Print suite-level result
			SetCursorColor(FAnsiColor::DWHITE);
			FLog::Print("Running Unit Test: ");
			SetCursorColor(FAnsiColor::WHITE);
			FLog::Print("%s", pSuite);

			SetCursorColor(FAnsiColor::DWHITE);
			SetCursorColumn(ResultColumn);
			FLog::Print(" [");

			if (nSuiteFailed == 0)
			{
				SetCursorColor(FAnsiColor::GREEN);
				FLog::Print("PASS");
				nPassed += nSuiteTests;
			}
			else
			{
				SetCursorColor(FAnsiColor::RED);
				FLog::Print("FAIL");
				nFailed += nSuiteFailed;
				nPassed += nSuiteTests - nSuiteFailed;
			}

			SetCursorColor(FAnsiColor::DWHITE);
			FLog::Print("]\n");

			// On failure expand to show each sub-test
			if (nSuiteFailed > 0)
			{
				for (int j = 0; j < nSuiteTests; j++)
				{
					const LUnitTest& rSub = ms_aUnitTests[iSuiteStart + j];
					const bool bSubFailed = aReturnCodes[j] != 0;
					SetCursorColor(FAnsiColor::DWHITE);
					FLog::Print(bSubFailed ? "> " : "- ");
					SetCursorColor(FAnsiColor::WHITE);
					FLog::Print("%s", rSub.m_pName);

					SetCursorColor(FAnsiColor::DWHITE);
					SetCursorColumn(ResultColumn);
					FLog::Print(" [");

					if (aReturnCodes[j] == 0)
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
						FLog::Print("%i", aReturnCodes[j]);
					}

					SetCursorColor(FAnsiColor::DWHITE);
					FLog::Print("]\n");
				}
			}

			delete[] aReturnCodes;
		}
	}

	// Print summary
	if (nFailed > 0)
		SetCursorColor(FAnsiColor::RED);
	else
		SetCursorColor(FAnsiColor::DWHITE);

	FLog::Print("\n======== %i passed, %i failed ========\n\n", nPassed, nFailed);

	if (FPlatform::IsDebuggerPresent())
		FPlatform::ThreadSleep(FDuration::FromSeconds(2.0));

	return nFailed == 0;
}

// ----------------------------------------------------------------
// Function:	Main
// Description:	N/A
// ----------------------------------------------------------------
int FUnitTestApplication::Main(int nArgs, const char** ppArgs)
{
	FCommandLine CommandLine;
	if (CommandLine.Parse(nArgs, ppArgs, g_CommandLineDecl) == false)
		return 1;

	SetColoredText(CommandLine.GetSwitch(F_UNITTEST_SWITCH_NOCOLORS) == false);

	return RunAll() ? 0 : 1;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description:	N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	FSharedPtr<FUnitTestApplication> UnitTestApp = FClassFactory::Create<FUnitTestApplication>();
	return UnitTestApp->Main(nArgs, ppArgs);
}
