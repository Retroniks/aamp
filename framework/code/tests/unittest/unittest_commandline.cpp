// ----------------------------------------------------------------
// File: unittest_commandline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log/log.h>
#include <framework/base/log/threadlogger.h>
#include <framework/base/text/commandline.h>
#include "unittest.h"

enum
{
	F_COMMANDLINE_SWITCH_VERBOSE,
	F_COMMANDLINE_SWITCH_OUTPUT
};

static const FCommandLine::LCommandDeclaration g_CommandDecls[] =
{
	{ "build", "Build a target" },
};

static const FCommandLine::LSwitchDeclaration g_SwitchDecls[] =
{
	{ 'v', "verbose", "Enable verbose output", 0 },
	{ 0, "output", "Set the output", FCommandLine::SWITCHFLAG_REQUIRE_VALUE },
};

static const FCommandLine::LDeclaration g_Decl =
{
	g_CommandDecls, F_ARRAY_LENGTH(g_CommandDecls),
	g_SwitchDecls, F_ARRAY_LENGTH(g_SwitchDecls)
};

// ----------------------------------------------------------------
// Function:	ParseFailsWithError
// Description:	Parse arguments and verify the expected error
// ----------------------------------------------------------------
static bool ParseFailsWithError(FCommandLine& rCommandLine, int nArgs, const char** ppArgs, const char* pExpectedError)
{
	FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	if (rCommandLine.Parse(nArgs, ppArgs, g_Decl))
		return false;
	if (Logger.GetNumErrors() != 1)
		return false;
	return Logger.GetErrors()[0] == pExpectedError;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_Parse
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_Parse()
{
	FCommandLine CommandLine;
	const char* aArgs[] =
	{
		"tool",
		"executable-argument",
		"--verbose",
		"build",
		"command-argument",
		"--output=result"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_Decl))
		return __LINE__;

	FArray<FStaticString> Arguments;
	CommandLine.GetExecutableArguments(Arguments);
	if (Arguments.GetNum() != 1 || Arguments[0] != "executable-argument")
		return __LINE__;

	if (CommandLine.GetNumCommands() != 1)
		return __LINE__;
	if (CommandLine.GetCommand(0, Arguments) != 0)
		return __LINE__;
	if (Arguments.GetNum() != 1 || Arguments[0] != "command-argument")
		return __LINE__;

	if (!CommandLine.GetSwitch(F_COMMANDLINE_SWITCH_VERBOSE))
		return __LINE__;
	FString Value;
	if (!CommandLine.GetSwitch(F_COMMANDLINE_SWITCH_OUTPUT, &Value) || Value != "result")
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "Parse", FUnitTest_FCommandLine_Parse);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_Reset
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_Reset()
{
	FCommandLine CommandLine;
	const char* aArgs[] =
	{
		"tool",
		"executable-argument",
		"build",
		"command-argument",
		"--output=result"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_Decl))
		return __LINE__;

	const char* aSecondArgs[] =
	{
		"tool",
		"-v"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aSecondArgs), aSecondArgs, g_Decl))
		return __LINE__;

	FArray<FStaticString> Arguments;
	CommandLine.GetExecutableArguments(Arguments);
	if (Arguments.GetNum() != 0)
		return __LINE__;
	if (CommandLine.GetNumCommands() != 0)
		return __LINE__;
	if (!CommandLine.GetSwitch(F_COMMANDLINE_SWITCH_VERBOSE))
		return __LINE__;
	if (CommandLine.GetSwitch(F_COMMANDLINE_SWITCH_OUTPUT))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "Reset", FUnitTest_FCommandLine_Reset);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_Errors
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_Errors()
{
	FCommandLine CommandLine;

	const char* aInvalidSyntaxArgs[] = { "tool", "-verbose" };
	if (!ParseFailsWithError(CommandLine, F_ARRAY_LENGTH(aInvalidSyntaxArgs), aInvalidSyntaxArgs, "[ERROR] '-verbose' is not a valid switch syntax\n"))
		return __LINE__;

	const char* aUnknownSwitchArgs[] = { "tool", "--missing" };
	if (!ParseFailsWithError(CommandLine, F_ARRAY_LENGTH(aUnknownSwitchArgs), aUnknownSwitchArgs, "[ERROR] '--missing' is not a valid switch\n"))
		return __LINE__;

	const char* aDuplicateSwitchArgs[] = { "tool", "--verbose", "-v" };
	if (!ParseFailsWithError(CommandLine, F_ARRAY_LENGTH(aDuplicateSwitchArgs), aDuplicateSwitchArgs, "[ERROR] switch '-v' passed twice\n"))
		return __LINE__;

	const char* aMissingValueArgs[] = { "tool", "--output" };
	if (!ParseFailsWithError(CommandLine, F_ARRAY_LENGTH(aMissingValueArgs), aMissingValueArgs, "[ERROR] switch '--output' requires a value\n"))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "Errors", FUnitTest_FCommandLine_Errors);
