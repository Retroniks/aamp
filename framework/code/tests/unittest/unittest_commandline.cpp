// ----------------------------------------------------------------
// File: unittest_commandline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log/log.h>
#include <framework/base/log/threadlogger.h>
#include <framework/base/text/commandline.h>
#include "unittest.h"

static constexpr FCommandLineSwitchDef SWITCH_VERBOSE = { 'v', "verbose", "Enable verbose output", 0 };
static constexpr FCommandLineSwitchDef SWITCH_OUTPUT = { 0, "output", "Set the output", FCommandLineSwitchDef::REQUIRE_VALUE };
static constexpr FCommandLineSwitchDef SWITCH_COUNT = { 0, "count", "Set the count", FCommandLineSwitchDef::REQUIRE_VALUE };
static constexpr FCommandLineSwitchDef SWITCH_GAIN = { 0, "gain", "Set the gain", FCommandLineSwitchDef::REQUIRE_VALUE };
static constexpr FCommandLineSwitchDef SWITCH_DELAY = { 0, "delay", "Set the delay", FCommandLineSwitchDef::OPTIONAL_VALUE };

static constexpr FCommandLineCommandDef COMMAND_DEFS[] =
{
	{ "build", "Build a target" },
};

// ----------------------------------------------------------------
// Function:	RegisterSwitches
// Description:	Register the switches shared by the tests
// ----------------------------------------------------------------
static void RegisterSwitches(FCommandLine& rCommandLine)
{
	rCommandLine.RegisterSwitch(SWITCH_VERBOSE);
	rCommandLine.RegisterSwitch(SWITCH_OUTPUT);
	rCommandLine.RegisterSwitch(SWITCH_COUNT);
	rCommandLine.RegisterSwitch(SWITCH_GAIN);
	rCommandLine.RegisterSwitch(SWITCH_DELAY);
}

// ----------------------------------------------------------------
// Class:		FPrintLogger
// Description:	Captures plain print output
// ----------------------------------------------------------------
class FPrintLogger final : public FLogger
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
	FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	if (rCommandLine.Parse(nArgs, ppArgs, COMMAND_DEFS))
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
	RegisterSwitches(CommandLine);
	const char* aArgs[] =
	{
		"tool",
		"executable-argument",
		"--verbose",
		"build",
		"command-argument",
		"--output=result"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
		return __LINE__;

	const FArray<FStaticString>& ExeArguments = CommandLine.GetExecutableArguments();
	if (ExeArguments.GetNum() != 1 || ExeArguments[0] != "executable-argument")
		return __LINE__;

	FArray<FStaticString> Arguments;
	if (CommandLine.GetNumCommands() != 1)
		return __LINE__;
	if (CommandLine.GetCommand(0, Arguments) != 0)
		return __LINE__;
	if (Arguments.GetNum() != 1 || Arguments[0] != "command-argument")
		return __LINE__;

	if (!CommandLine.HasSwitch(SWITCH_VERBOSE))
		return __LINE__;
	FString Value;
	if (!CommandLine.GetSwitchValue(SWITCH_OUTPUT, Value) || Value != "result")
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
	RegisterSwitches(CommandLine);
	const char* aArgs[] =
	{
		"tool",
		"executable-argument",
		"build",
		"command-argument",
		"--output=result"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
		return __LINE__;

	const char* aSecondArgs[] =
	{
		"tool",
		"-v"
	};
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aSecondArgs), aSecondArgs, COMMAND_DEFS))
		return __LINE__;

	if (CommandLine.GetExecutableArguments().GetNum() != 0)
		return __LINE__;
	if (CommandLine.GetNumCommands() != 0)
		return __LINE__;
	if (!CommandLine.HasSwitch(SWITCH_VERBOSE))
		return __LINE__;
	if (CommandLine.HasSwitch(SWITCH_OUTPUT))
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
	RegisterSwitches(CommandLine);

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
// Function:	ParseSwitchFails
// Description:	Parse a single argument and verify that getting the switch as a number fails with the expected error and keeps the value
// ----------------------------------------------------------------
template <typename T>
static bool ParseSwitchFails(const char* pArg, const FCommandLineSwitchDef& Switch, T Min, T Max, const char* pExpectedError)
{
	const char* aArgs[] = { "tool", pArg };
	FCommandLine CommandLine;
	RegisterSwitches(CommandLine);
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
		return false;

	FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	T Value = T(7);
	bool bResult = true;
	if constexpr (std::is_same_v<T, int32>)
		bResult = CommandLine.ParseSwitchValue(Switch, Value, Min, Max);
	else
		bResult = CommandLine.ParseSwitchValue(Switch, Value, Min, Max);

	if (bResult || Value != T(7))
		return false;
	if (Logger.GetNumErrors() != 1)
		return false;

	return Logger.GetErrors()[0] == pExpectedError;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_ParseSwitchInt32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_ParseSwitchInt32()
{
	FCommandLine CommandLine;
	RegisterSwitches(CommandLine);
	const char* aArgs[] = { "tool", "--count=42" };
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
		return __LINE__;

	int32 Value = 7;
	if (!CommandLine.ParseSwitchValue(SWITCH_COUNT, Value, 1, 100) || Value != 42)
		return __LINE__;

	// A switch that was not passed returns true and leaves the value untouched and logs nothing
	{
		FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
		FScopeLogger ScopeLogger(&Logger);

		Value = 7;
		if (!CommandLine.ParseSwitchValue(SWITCH_OUTPUT, Value, 1, 100) || Value != 7)
			return __LINE__;
		if (Logger.GetNumErrors() != 0)
			return __LINE__;
	}

	if (!ParseSwitchFails<int32>("--count=abc", SWITCH_COUNT, 1, 100, "[ERROR] '--count=abc' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!ParseSwitchFails<int32>("--count=12abc", SWITCH_COUNT, 1, 100, "[ERROR] '--count=12abc' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!ParseSwitchFails<int32>("--count=", SWITCH_COUNT, 1, 100, "[ERROR] '--count=' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!ParseSwitchFails<int32>("--count=0", SWITCH_COUNT, 1, 100, "[ERROR] '--count=0' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!ParseSwitchFails<int32>("--count=101", SWITCH_COUNT, 1, 100, "[ERROR] '--count=101' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "ParseSwitchValue", FUnitTest_FCommandLine_ParseSwitchInt32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_ParseSwitchFloat32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_ParseSwitchFloat32()
{
	FCommandLine CommandLine;
	RegisterSwitches(CommandLine);
	const char* aArgs[] = { "tool", "--gain=-14.5" };
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
		return __LINE__;

	float32 Value = 7.0f;
	if (!CommandLine.ParseSwitchValue(SWITCH_GAIN, Value, -70.0f, 0.0f) || Value != -14.5f)
		return __LINE__;

	// A switch that was not passed returns true and leaves the value untouched and logs nothing
	{
		FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
		FScopeLogger ScopeLogger(&Logger);

		Value = 7.0f;
		if (!CommandLine.ParseSwitchValue(SWITCH_COUNT, Value, -70.0f, 0.0f) || Value != 7.0f)
			return __LINE__;
		if (Logger.GetNumErrors() != 0)
			return __LINE__;
	}

	const char* aIntegerArgs[] = { "tool", "--gain=-14" };
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aIntegerArgs), aIntegerArgs, COMMAND_DEFS))
		return __LINE__;
	if (!CommandLine.ParseSwitchValue(SWITCH_GAIN, Value, -70.0f, 0.0f) || Value != -14.0f)
		return __LINE__;

	if (!ParseSwitchFails<float32>("--gain=abc", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=abc' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!ParseSwitchFails<float32>("--gain=-14db", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=-14db' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!ParseSwitchFails<float32>("--gain=", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!ParseSwitchFails<float32>("--gain=nan", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=nan' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!ParseSwitchFails<float32>("--gain=inf", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=inf' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!ParseSwitchFails<float32>("--gain=5", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=5' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;
	if (!ParseSwitchFails<float32>("--gain=-80", SWITCH_GAIN, -70.0f, 0.0f, "[ERROR] '--gain=-80' is not a valid value, expected a number from -70 to 0\n"))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "ParseSwitchValue", FUnitTest_FCommandLine_ParseSwitchFloat32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_OptionalValue
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_OptionalValue()
{
	// Passed without a value, the switch is present and the number is left untouched without an error
	{
		const char* aArgs[] = { "tool", "--delay" };
		FCommandLine CommandLine;
		RegisterSwitches(CommandLine);
		if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
			return __LINE__;
		if (!CommandLine.HasSwitch(SWITCH_DELAY))
			return __LINE__;

		FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
		FScopeLogger ScopeLogger(&Logger);

		int32 IntValue = 7;
		if (!CommandLine.ParseSwitchValue(SWITCH_DELAY, IntValue, 1, 100) || IntValue != 7)
			return __LINE__;
		float32 FloatValue = 7.0f;
		if (!CommandLine.ParseSwitchValue(SWITCH_DELAY, FloatValue, 1.0f, 100.0f) || FloatValue != 7.0f)
			return __LINE__;
		if (Logger.GetNumErrors() != 0)
			return __LINE__;
	}

	// An empty value is the same as no value
	{
		const char* aArgs[] = { "tool", "--delay=" };
		FCommandLine CommandLine;
		RegisterSwitches(CommandLine);
		if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
			return __LINE__;

		int32 Value = 7;
		if (!CommandLine.ParseSwitchValue(SWITCH_DELAY, Value, 1, 100) || Value != 7)
			return __LINE__;
	}

	// Passed with a value
	{
		const char* aArgs[] = { "tool", "--delay=42" };
		FCommandLine CommandLine;
		RegisterSwitches(CommandLine);
		if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
			return __LINE__;

		int32 IntValue = 7;
		if (!CommandLine.ParseSwitchValue(SWITCH_DELAY, IntValue, 1, 100) || IntValue != 42)
			return __LINE__;
		float32 FloatValue = 7.0f;
		if (!CommandLine.ParseSwitchValue(SWITCH_DELAY, FloatValue, 1.0f, 100.0f) || FloatValue != 42.0f)
			return __LINE__;
	}

	// An invalid value is still an error
	if (!ParseSwitchFails<int32>("--delay=abc", SWITCH_DELAY, 1, 100, "[ERROR] '--delay=abc' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;
	if (!ParseSwitchFails<int32>("--delay=101", SWITCH_DELAY, 1, 100, "[ERROR] '--delay=101' is not a valid value, expected a number from 1 to 100\n"))
		return __LINE__;

	// A switch with REQUIRE_VALUE still needs its value
	{
		const char* aArgs[] = { "tool", "--count" };
		FCommandLine CommandLine;
		RegisterSwitches(CommandLine);
		if (!ParseFailsWithError(CommandLine, F_ARRAY_LENGTH(aArgs), aArgs, "[ERROR] switch '--count' requires a value\n"))
			return __LINE__;
	}

	// The help shows the value as optional
	{
		const char* aArgs[] = { "tool" };
		FCommandLine CommandLine;
		RegisterSwitches(CommandLine);
		if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, COMMAND_DEFS))
			return __LINE__;

		FPrintLogger Logger;
		FScopeLogger ScopeLogger(&Logger);
		CommandLine.PrintHelp();

		if (Logger.GetLog().Find("--delay[=<val>]") == F_STRING_INVALID_POSITION)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "OptionalValue", FUnitTest_FCommandLine_OptionalValue);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLineDefCollector_Compose
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLineDefCollector_Compose()
{
	static constexpr FCommandLineCommandDef RUN_COMMAND_DEFS[] =
	{
		{ "run", "Run target" },
	};

	static constexpr FCommandLineSwitchDef ENGINE_SWITCH_SMOKE_TEST = { 0, "smoke-test", "Run smoke test", 0 };
	static constexpr FCommandLineSwitchDef GAME_SWITCH_LEVEL = { 0, "level", "Set level", FCommandLineSwitchDef::REQUIRE_VALUE };

	FCommandLineDefCollector DefCollector;
	if (!DefCollector.AddSwitch(ENGINE_SWITCH_SMOKE_TEST))
		return __LINE__;
	if (!DefCollector.AddCommands(RUN_COMMAND_DEFS, F_ARRAY_LENGTH(RUN_COMMAND_DEFS)))
		return __LINE__;
	if (!DefCollector.AddSwitch(GAME_SWITCH_LEVEL))
		return __LINE__;

	const char* aArgs[] =
	{
		"tool",
		"--smoke-test",
		"run",
		"--level=test"
	};

	FCommandLine CommandLine;
	for (const FCommandLineSwitchDef* pSwitchDef : DefCollector.GetSwitchDefs())
	{
		if (!CommandLine.RegisterSwitch(*pSwitchDef))
			return __LINE__;
	}

	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, DefCollector.GetCommandDefs()))
		return __LINE__;

	if (!CommandLine.HasSwitch(ENGINE_SWITCH_SMOKE_TEST))
		return __LINE__;

	FString Value;
	if (!CommandLine.GetSwitchValue(GAME_SWITCH_LEVEL, Value) || Value != "test")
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
	static constexpr FCommandLineCommandDef HELP_COMMAND_DEFS[] =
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
	RegisterSwitches(CommandLine);
	if (!CommandLine.Parse(F_ARRAY_LENGTH(aArgs), aArgs, HELP_COMMAND_DEFS))
		return __LINE__;

	FPrintLogger Logger;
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
	static constexpr FCommandLineSwitchDef SWITCH_SMOKE_TEST = { 's', "smoke-test", "Run smoke test", 0 };
	static constexpr FCommandLineSwitchDef SWITCH_SMOKE_TEST_SAME_LONG_NAME = { 0, "smoke-test", "Run smoke test again", 0 };
	static constexpr FCommandLineSwitchDef SWITCH_OTHER_SAME_SHORT_NAME = { 's', "other", "Other switch", 0 };

	FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	FCommandLineDefCollector DefCollector;
	if (!DefCollector.AddSwitch(SWITCH_SMOKE_TEST))
		return __LINE__;

	// The same definition twice
	if (DefCollector.AddSwitch(SWITCH_SMOKE_TEST))
		return __LINE__;
	if (Logger.GetNumErrors() != 1)
		return __LINE__;

	// A different definition with the same long name
	if (DefCollector.AddSwitch(SWITCH_SMOKE_TEST_SAME_LONG_NAME))
		return __LINE__;
	if (Logger.GetNumErrors() != 2)
		return __LINE__;

	// A different definition with the same short name
	if (DefCollector.AddSwitch(SWITCH_OTHER_SAME_SHORT_NAME))
		return __LINE__;
	if (Logger.GetNumErrors() != 3)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLineDefCollector", "DuplicateSwitch", FUnitTest_FCommandLineDefCollector_DuplicateSwitch);

// ----------------------------------------------------------------
// Function:	FUnitTest_FCommandLine_RegisterSwitch
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FCommandLine_RegisterSwitch()
{
	static constexpr FCommandLineSwitchDef SWITCH_SMOKE_TEST = { 's', "smoke-test", "Run smoke test", 0 };
	static constexpr FCommandLineSwitchDef SWITCH_SMOKE_TEST_SAME_LONG_NAME = { 0, "smoke-test", "Run smoke test again", 0 };
	static constexpr FCommandLineSwitchDef SWITCH_OTHER_SAME_SHORT_NAME = { 's', "other", "Other switch", 0 };

	FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	FCommandLine CommandLine;
	if (!CommandLine.RegisterSwitch(SWITCH_SMOKE_TEST))
		return __LINE__;
	if (CommandLine.RegisterSwitch(SWITCH_SMOKE_TEST))
		return __LINE__;
	if (CommandLine.RegisterSwitch(SWITCH_SMOKE_TEST_SAME_LONG_NAME))
		return __LINE__;
	if (CommandLine.RegisterSwitch(SWITCH_OTHER_SAME_SHORT_NAME))
		return __LINE__;
	if (Logger.GetNumErrors() != 3)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCommandLine", "RegisterSwitch", FUnitTest_FCommandLine_RegisterSwitch);
