// ----------------------------------------------------------------
// File: unittestapp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/consoleapp/consoleapplication.h>

// Function pointer type for unit tests
using FUnitTestFunc = int(*)();

// Unit test flags
enum FUnitTestFlag
{
	F_UNITTEST_FLAG_NONE = 0,
	F_UNITTEST_FLAG_NON_HERMETIC = F_BIT(0),
};

// ----------------------------------------------------------------
// Class:		FUnitTestApplication
// Description:	N/A
// ----------------------------------------------------------------
class FUnitTestApplication : public FConsoleApplication
{
	F_CLASS_DECLARE(FUnitTestApplication, FConsoleApplication);

	struct LUnitTest
	{
		const char* m_pSuite;
		const char* m_pName;
		FUnitTestFunc m_pfnRun;
		int m_Flags;
	};

public:
	// Main entry
	virtual int Main(int nArgs, const char** ppArgs) override final;
	// Register a unit test
	static void Register(const char* pSuite, const char* pName, FUnitTestFunc pfnUnitTest, int Flags);

private:
	// Run all registered unit tests
	bool RunAll(int ExcludedFlags);

	static constexpr int MAX_UNITTESTS = 256;
	static int ms_nUnitTests;
	static LUnitTest ms_aUnitTests[MAX_UNITTESTS];
};

// Macro to register a unit test with flags
#define F_UNITTEST_REGISTER_FLAGS(Suite, Name, Function, Flags)								\
	struct FUnitTestRegister_##Function														\
	{																						\
		FUnitTestRegister_##Function()														\
		{																					\
			FUnitTestApplication::Register(Suite, Name, Function, Flags);					\
		}																					\
	} g_UnitTestRegister_##Function

// Macro to register a unit test
#define F_UNITTEST_REGISTER(Suite, Name, Function)											\
	F_UNITTEST_REGISTER_FLAGS(Suite, Name, Function, F_UNITTEST_FLAG_NONE)
