// ----------------------------------------------------------------
// File: unittester.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

typedef bool(*FUnitTestFunc)();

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
		FUnitTestFunc m_pfnRun;
		const char* m_pName;
	};

public:
	// Register a unit test
	static void Register(FUnitTestFunc pfnUnitTest, const char* pName);
	// Run all tests
	static bool Run();

private:
	static LUnitTest ms_aUnitTests[MAX_UNITTESTS];
	static int ms_nUnitTests;
};

#define F_UNITTEST_REGISTER(Function, Name)													\
	struct FUnitTestRegister_##Function														\
	{																						\
		FUnitTestRegister_##Function()														\
		{																					\
			FUnitTester::Register(Function, Name);											\
		}																					\
	} g_UnitTestRegister_##Function;
