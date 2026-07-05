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
	F_UNITTEST_SWITCH_NOCOLORS,
	F_UNITTEST_SWITCH_EXCLUDE_NON_HERMETIC
};

// Switch declarations
const FCommandLine::LSwitchDeclaration g_SwitchDecls[] =
{
	{ 0, "no-colors", "Disable colored output", 0 },
	{ 0, "exclude-non-hermetic", "Exclude tests that access state outside the working directory", 0 },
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
void FUnitTestApplication::Register(const char* pSuite, const char* pName, FUnitTestFunc pfnUnitTest, int Flags)
{
	F_ASSERT(ms_nUnitTests < MAX_UNITTESTS);

	LUnitTest UnitTest;
	UnitTest.m_pSuite = pSuite;
	UnitTest.m_pName = pName;
	UnitTest.m_pfnRun = pfnUnitTest;
	UnitTest.m_Flags = Flags;
	ms_aUnitTests[ms_nUnitTests++] = UnitTest;
}

// ----------------------------------------------------------------
// Function:	RunAll
// Description:	N/A
// ----------------------------------------------------------------
bool FUnitTestApplication::RunAll(int ExcludedFlags)
{
	FLog::Print("Platform: %s\n", FSystem::GetInstance().GetInfo().m_PlatformString.GetPtr());
	FLog::Print("Defines used: %s\n", FSystem::GetInstance().GetInfo().m_DefinesUsed.GetPtr());
	FLog::Print("Number of threads: %i\n\n", FSystem::GetInstance().GetInfo().m_nHardwareThreads);

	int nPassed = 0;
	int nFailed = 0;
	int nSkipped = 0;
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

			const bool bSkipped = (rFirst.m_Flags & ExcludedFlags) != 0;
			const int ReturnCode = bSkipped ? 0 : rFirst.m_pfnRun();

			SetCursorColor(FAnsiColor::DWHITE);
			SetCursorColumn(ResultColumn);
			FLog::Print(" [");

			if (bSkipped)
			{
				SetCursorColor(FAnsiColor::YELLOW);
				FLog::Print("SKIP");
				nSkipped++;
			}
			else if (ReturnCode == 0)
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
			bool* aSkipped = new bool[nSuiteTests];
			int nSuiteFailed = 0;
			int nSuiteSkipped = 0;

			for (int j = 0; j < nSuiteTests; j++)
			{
				const LUnitTest& rSub = ms_aUnitTests[iSuiteStart + j];
				if ((rSub.m_Flags & ExcludedFlags) != 0)
				{
					aReturnCodes[j] = 0;
					aSkipped[j] = true;
					nSuiteSkipped++;
					continue;
				}

				aSkipped[j] = false;
				aReturnCodes[j] = rSub.m_pfnRun();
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

			const int nSuiteRun = nSuiteTests - nSuiteSkipped;
			if (nSuiteRun == 0)
			{
				SetCursorColor(FAnsiColor::YELLOW);
				FLog::Print("SKIP");
			}
			else if (nSuiteFailed == 0)
			{
				SetCursorColor(FAnsiColor::GREEN);
				FLog::Print("PASS");
				nPassed += nSuiteRun;
			}
			else
			{
				SetCursorColor(FAnsiColor::RED);
				FLog::Print("FAIL");
				nFailed += nSuiteFailed;
				nPassed += nSuiteRun - nSuiteFailed;
			}
			nSkipped += nSuiteSkipped;

			SetCursorColor(FAnsiColor::DWHITE);
			FLog::Print("]\n");

			// On failure show every sub-test, otherwise show only skipped sub-tests
			if (nSuiteFailed > 0 || nSuiteSkipped > 0)
			{
				for (int j = 0; j < nSuiteTests; j++)
				{
					const LUnitTest& rSub = ms_aUnitTests[iSuiteStart + j];
					const bool bSubSkipped = aSkipped[j];
					const bool bSubFailed = !bSubSkipped && aReturnCodes[j] != 0;
					if (nSuiteFailed == 0 && !bSubSkipped)
						continue;

					SetCursorColor(FAnsiColor::DWHITE);
					FLog::Print(bSubFailed && !bSubSkipped ? "> " : "- ");
					SetCursorColor(FAnsiColor::WHITE);
					FLog::Print("%s", rSub.m_pName);

					SetCursorColor(FAnsiColor::DWHITE);
					SetCursorColumn(ResultColumn);
					FLog::Print(" [");

					if (bSubSkipped)
					{
						SetCursorColor(FAnsiColor::YELLOW);
						FLog::Print("SKIP");
					}
					else if (aReturnCodes[j] == 0)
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

			delete[] aSkipped;
			delete[] aReturnCodes;
		}
	}

	// Print summary
	if (nFailed > 0)
		SetCursorColor(FAnsiColor::RED);
	else
		SetCursorColor(FAnsiColor::DWHITE);

	FLog::Print("\n======== %i passed, %i failed, %i skipped ========\n\n", nPassed, nFailed, nSkipped);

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

	int ExcludedFlags = F_UNITTEST_FLAG_NONE;
	if (CommandLine.GetSwitch(F_UNITTEST_SWITCH_EXCLUDE_NON_HERMETIC))
		ExcludedFlags |= F_UNITTEST_FLAG_NON_HERMETIC;

	return RunAll(ExcludedFlags) ? 0 : 1;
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
