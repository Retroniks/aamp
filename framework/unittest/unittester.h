// ----------------------------------------------------------------
// File: unittester.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

typedef int(*FUnitTestFunc)();

// ----------------------------------------------------------------
// Class:		FUnitTester
// Description: N/A
// ----------------------------------------------------------------
class FUnitTester
{
	enum
	{
		MAX_UNITTESTS = 128
	};

	struct LUnitTest
	{
		const char* m_pName;
		FUnitTestFunc m_pfnRun;
	};

public:
	// Register a unit test
	static void Register(const char* pName, FUnitTestFunc pfnUnitTest);
	// Run all tests
	static bool Run(bool bColoredOutput);

private:
	static LUnitTest ms_aUnitTests[MAX_UNITTESTS];
	static int ms_nUnitTests;
};

#define F_UNITTEST_REGISTER(Name, Function)													\
	struct FUnitTestRegister_##Function														\
	{																						\
		FUnitTestRegister_##Function()														\
		{																					\
			FUnitTester::Register(Name, Function);											\
		}																					\
	} g_UnitTestRegister_##Function;
