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
	F_COMMANDLINE_SWITCH_OUTPUT,
	F_COMMANDLINE_SWITCH_COUNT,
	F_COMMANDLINE_SWITCH_GAIN
};

static const FCommandLineCommandDef g_CommandDefs[] =
{
	{ "build", "Build a target" },
};

static const FCommandLineSwitchDef g_SwitchDefs[] =
{
	{ 'v', "verbose", "Enable verbose output", 0 },
	{ 0, "output", "Set the output", FCommandLineSwitchDef::REQUIRE_VALUE },
	{ 0, "count", "Set the count", FCommandLineSwitchDef::REQUIRE_VALUE },
	{ 0, "gain", "Set the gain", FCommandLineSwitchDef::REQUIRE_VALUE },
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
// Function:	GetSwitchFails
// Description:	Parse a single argument and verify that getting the switch as a number fails with the expected error and keeps the value
// ----------------------------------------------------------------
template <typename T>
static bool GetSwitchFails(const char* pArg, int iSwitchDef, T Min, T Max, const char* pExpectedError)
{
	const char* aArgs[] = { "tool", pArg };
	FCommandLine CommandLine;
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_CommandDefs, g_SwitchDefs))
		return false;

	FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	T Value = T(7);
	bool bResult = true;
	if constexpr (std::is_same_v<T, int32>)
		bResult = CommandLine.GetSwitchInt32(iSwitchDef, Value, Min, Max, T(3));
	else
		bResult = CommandLine.GetSwitchFloat32(iSwitchDef, Value, Min, Max, T(3));

	if (bResult || Value != T(7))
		return false;
	if (Logger.GetNumErrors() != 1)
		return false;

	return Logger.GetErrors()[0] == pExpectedError;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_GetSwitchInt32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_GetSwitchInt32()
{
	FCommandLine CommandLine;
	const char* aArgs[] = { "tool", "--count=42" };
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_CommandDefs, g_SwitchDefs))
		return __LINE__;

	int32 Value = 7;
	if (!CommandLine.GetSwitchInt32(F_COMMANDLINE_SWITCH_COUNT, Value, 1, 100, 5) || Value != 42)
		return __LINE__;

	// A switch that was not passed returns true with the default, which is not range checked, and logs nothing
	{
		FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
		FScopeLogger ScopeLogger(&Logger);

		Value = 7;
		if (!CommandLine.GetSwitchInt32(F_COMMANDLINE_SWITCH_VERBOSE, Value, 1, 100, 0) || Value != 0)
			return __LINE__;
		if (Logger.GetNumErrors() != 0)
			return __LINE__;
	}

	if (!GetSwitchFails<int32>("--count=abc", F_COMMANDLINE_SWITCH_COUNT, 1, 100, "[ERROR] '--count=abc' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!GetSwitchFails<int32>("--count=12abc", F_COMMANDLINE_SWITCH_COUNT, 1, 100, "[ERROR] '--count=12abc' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!GetSwitchFails<int32>("--count=", F_COMMANDLINE_SWITCH_COUNT, 1, 100, "[ERROR] '--count=' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!GetSwitchFails<int32>("--count=0", F_COMMANDLINE_SWITCH_COUNT, 1, 100, "[ERROR] '--count=0' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!GetSwitchFails<int32>("--count=101", F_COMMANDLINE_SWITCH_COUNT, 1, 100, "[ERROR] '--count=101' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "GetSwitchInt32", FUnitTest_FCommandLine_GetSwitchInt32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_GetSwitchFloat32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_GetSwitchFloat32()
{
	FCommandLine CommandLine;
	const char* aArgs[] = { "tool", "--gain=-14.5" };
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, g_CommandDefs, g_SwitchDefs))
		return __LINE__;

	float32 Value = 7.0f;
	if (!CommandLine.GetSwitchFloat32(F_COMMANDLINE_SWITCH_GAIN, Value, -70.0f, 0.0f, -5.0f) || Value != -14.5f)
		return __LINE__;

	// A switch that was not passed returns true with the default, which is not range checked, and logs nothing
	{
		FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
		FScopeLogger ScopeLogger(&Logger);

		Value = 7.0f;
		if (!CommandLine.GetSwitchFloat32(F_COMMANDLINE_SWITCH_VERBOSE, Value, -70.0f, 0.0f, 12.0f) || Value != 12.0f)
			return __LINE__;
		if (Logger.GetNumErrors() != 0)
			return __LINE__;
	}

	const char* aIntegerArgs[] = { "tool", "--gain=-14" };
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aIntegerArgs), aIntegerArgs, g_CommandDefs, g_SwitchDefs))
		return __LINE__;
	if (!CommandLine.GetSwitchFloat32(F_COMMANDLINE_SWITCH_GAIN, Value, -70.0f, 0.0f, -5.0f) || Value != -14.0f)
		return __LINE__;

	if (!GetSwitchFails<float32>("--gain=abc", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=abc' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!GetSwitchFails<float32>("--gain=-14db", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=-14db' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!GetSwitchFails<float32>("--gain=", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!GetSwitchFails<float32>("--gain=nan", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=nan' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!GetSwitchFails<float32>("--gain=inf", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=inf' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!GetSwitchFails<float32>("--gain=5", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=5' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!GetSwitchFails<float32>("--gain=-80", F_COMMANDLINE_SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=-80' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "GetSwitchFloat32", FUnitTest_FCommandLine_GetSwitchFloat32);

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
