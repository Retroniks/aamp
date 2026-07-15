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

static const FCommandLineCommandDef g_CommandDefs[] =
{
	{ "build", "Build a target" },
};

static const FCommandLineSwitchDef g_SwitchDefs[] =
{
	{ 'v', "verbose", "Enable verbose output", 0 },
	{ 0, "output", "Set the output", FCommandLineSwitchDef::REQUIRE_VALUE },
};

// ----------------------------------------------------------------
// Class:		LPrintLogger
// Description:	Captures plain print output
// ----------------------------------------------------------------
class LPrintLogger final : public FLogger
{
public:
	virtual bool OnPrint(const char* pMessage) override final
	{
		m_Log += pMessage;
		return false;
	}

	const FString& GetLog() const { return m_Log; }

private:
	FString m_Log;
};

// ----------------------------------------------------------------
// Function:	ParseFailsWithError
// Description:	Parse arguments and verify the expected error
// ----------------------------------------------------------------
static bool ParseFailsWithError(FCommandLine& rCommandLine, int nArgs, const char** ppArgs, const char* pExpectedError)
{
	FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	if (rCommandLine.Parse(nArgs, ppArgs, g_CommandDefs, g_SwitchDefs))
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
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_CommandDefs, g_SwitchDefs))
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
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_CommandDefs, g_SwitchDefs))
		return __LINE__;

	const char* aSecondArgs[] =
	{
		"tool",
		"-v"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aSecondArgs), aSecondArgs, g_CommandDefs, g_SwitchDefs))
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

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLineDefCollector_Compose
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLineDefCollector_Compose()
{
	static const FCommandLineCommandDef aCommandDefs[] =
	{
		{ "run", "Run target" },
	};

	static const FCommandLineSwitchDef aEngineSwitchDefs[] =
	{
		{ 0, "smoke-test", "Run smoke test", 0 },
	};

	static const FCommandLineSwitchDef aGameSwitchDefs[] =
	{
		{ 0, "level", "Set level", FCommandLineSwitchDef::REQUIRE_VALUE },
	};

	FCommandLineDefCollector DefCollector;
	if (!DefCollector.AddSwitches(aEngineSwitchDefs, F_ARRAY_LENGTH(aEngineSwitchDefs)))
		return __LINE__;
	if (!DefCollector.AddCommands(aCommandDefs, F_ARRAY_LENGTH(aCommandDefs)))
		return __LINE__;
	if (!DefCollector.AddSwitches(aGameSwitchDefs, F_ARRAY_LENGTH(aGameSwitchDefs)))
		return __LINE__;

	const char* aArgs[] =
	{
		"tool",
		"--smoke-test",
		"run",
		"--level=test"
	};

	FCommandLine CommandLine;
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, DefCollector.GetCommandDefs(), DefCollector.GetSwitchDefs()))
		return __LINE__;

	if (!CommandLine.GetSwitch("smoke-test"))
		return __LINE__;

	FString Value;
	if (!CommandLine.GetSwitch("level", &Value) || Value != "test")
		return __LINE__;

	FArray<FStaticString> Arguments;
	if (CommandLine.GetCommand(0, Arguments) != 0)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLineDefCollector", "Compose", FUnitTest_FCommandLineDefCollector_Compose);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_PrintHelpGroups
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_PrintHelpGroups()
{
	static const FCommandLineCommandDef aCommandDefs[] =
	{
		{ "package", "Package commands" },
		{ "list", "List package contents", "package" },
		{ "resolve", "Resolve external package resources", "package" },
		{ "cook", "Cook resources" },
	};

	const char* aArgs[] =
	{
		"tool"
	};

	FCommandLine CommandLine;
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, aCommandDefs, g_SwitchDefs))
		return __LINE__;

	LPrintLogger Logger;
	FScopeLogger ScopeLogger(&Logger);
	CommandLine.PrintHelp();

	const FString& Log = Logger.GetLog();
	if (Log.Find("Commands:\n") == F_STRING_INVALID_POSITION)
		return __LINE__;
	if (Log.Find("  package") == F_STRING_INVALID_POSITION)
		return __LINE__;
	if (Log.Find("  cook") == F_STRING_INVALID_POSITION)
		return __LINE__;
	if (Log.Find("package subcommands:\n") == F_STRING_INVALID_POSITION)
		return __LINE__;
	if (Log.Find("  list") == F_STRING_INVALID_POSITION)
		return __LINE__;
	if (Log.Find("  resolve") == F_STRING_INVALID_POSITION)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "PrintHelpGroups", FUnitTest_FCommandLine_PrintHelpGroups);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLineDefCollector_DuplicateSwitch
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLineDefCollector_DuplicateSwitch()
{
	static const FCommandLineSwitchDef aSwitchDefs[] =
	{
		{ 's', "smoke-test", "Run smoke test", 0 },
	};

	FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	FCommandLineDefCollector DefCollector;
	if (!DefCollector.AddSwitches(aSwitchDefs, F_ARRAY_LENGTH(aSwitchDefs)))
		return __LINE__;
	if (DefCollector.AddSwitches(aSwitchDefs, F_ARRAY_LENGTH(aSwitchDefs)))
		return __LINE__;
	if (Logger.GetNumErrors() != 1)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLineDefCollector", "DuplicateSwitch", FUnitTest_FCommandLineDefCollector_DuplicateSwitch);
