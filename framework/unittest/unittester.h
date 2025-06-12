// ----------------------------------------------------------------
// File: unittester.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/app/consoleapplication.h>

typedef int(*FUnitTestFunc)();

// ----------------------------------------------------------------
// Class:		FUnitTester
// Description: N/A
// ----------------------------------------------------------------
class FUnitTester : public FConsoleApplication
{
	F_CLASS_DECLARE(FUnitTester, FConsoleApplication);

	struct LUnitTest
	{
		const char* m_pName;
		FUnitTestFunc m_pfnRun;
	};

public:
	virtual int Main(int nArgs, const char** ppArgs) override;

	// Run all tests
	bool Run();

	// Register a unit test
	static void Register(const char* pName, FUnitTestFunc pfnUnitTest);

private:
	static constexpr int MAX_UNITTESTS = 128;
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
