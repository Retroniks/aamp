// ----------------------------------------------------------------
// File: unittester.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/terminal/terminalutil.h>
#include "unittester.h"

FUnitTester::LUnitTest FUnitTester::ms_aUnitTests[MAX_UNITTESTS];
int FUnitTester::ms_nUnitTests = 0;

// ----------------------------------------------------------------
// Function:	Register
// Description: N/A
// ----------------------------------------------------------------
void FUnitTester::Register(FUnitTestFunc pfnUnitTest, const char* pName)
{
	F_ASSERT(ms_nUnitTests < MAX_UNITTESTS);
	
	LUnitTest UnitTest;
	UnitTest.m_pfnRun = pfnUnitTest;
	UnitTest.m_pName = pName;
	ms_aUnitTests[ms_nUnitTests++] = UnitTest;
}

// ----------------------------------------------------------------
// Function:	Run
// Description: N/A
// ----------------------------------------------------------------
bool FUnitTester::Run()
{
	for (int i = 0; i < ms_nUnitTests; i++)
	{
		FLog::Print("Running Unit Test: %s\n", ms_aUnitTests[i].m_pName);

		const bool bPassed = ms_aUnitTests[i].m_pfnRun();
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int, const char**)
{
	return FUnitTester::Run() ? 0 : 1;
}
