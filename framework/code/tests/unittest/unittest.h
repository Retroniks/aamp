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
	};

public:
	// Main entry
	virtual int Main(int nArgs, const char** ppArgs) override final;
	// Register a unit test
	static void Register(const char* pSuite, const char* pName, FUnitTestFunc pfnUnitTest);

private:
	// Run all registered unit tests
	bool RunAll();

	static constexpr int MAX_UNITTESTS = 128;
	static int ms_nUnitTests;
	static LUnitTest ms_aUnitTests[MAX_UNITTESTS];
};

// Macro to register a unit test
#define F_UNITTEST_REGISTER(Suite, Name, Function)											\
	struct FUnitTestRegister_##Function														\
	{																						\
		FUnitTestRegister_##Function()														\
		{																					\
			FUnitTestApplication::Register(Suite, Name, Function);							\
		}																					\
	} g_UnitTestRegister_##Function
