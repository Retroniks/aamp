// ----------------------------------------------------------------
// File: commandline.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/arrayview.h>
#include <framework/base/container/path.h>
#include <framework/base/container/staticstring.h>

// ----------------------------------------------------------------
// Struct:		FCommandLineCommandDef
// Description:	Command definition
// ----------------------------------------------------------------
struct FCommandLineCommandDef
{
	const char* m_pName;
	const char* m_pHelp;
	const char* m_pParentName = nullptr; // nullptr means top-level command
};

// ----------------------------------------------------------------
// Struct:		FCommandLineSwitchDef
// Description:	Switch definition, a definition is identified by its address so it must exist once (in a .cpp or as inline constexpr in a header)
// ----------------------------------------------------------------
struct FCommandLineSwitchDef
{
	enum LFlag
	{
		HIDDEN 			= F_BIT(0),
		REQUIRE_VALUE	= F_BIT(1),
		OPTIONAL_VALUE	= F_BIT(2),
	};

	char m_ShortName; // 0 means no short name is available
	const char* m_pLongName; // nullptr means no long name is available
	const char* m_pHelp;
	int m_Flags;
};

// ----------------------------------------------------------------
// Class:		FCommandLineDefCollector
// Description:	Composed command line definition
// ----------------------------------------------------------------
class FCommandLineDefCollector
{
public:
	// Clear all definitions
	void Clear();
	// Add command definitions
	bool AddCommands(const FCommandLineCommandDef* pDefs, int nDefs);
	// Add a switch definition, it must outlive the collector
	bool AddSwitch(const FCommandLineSwitchDef& Def);
	// Returns command definitions
	FArrayView<const FCommandLineCommandDef> GetCommandDefs() const;
	// Returns switch definitions
	FArrayView<const FCommandLineSwitchDef* const> GetSwitchDefs() const;

private:
	FArray<FCommandLineCommandDef> m_CommandDefs;
	FArray<const FCommandLineSwitchDef*> m_SwitchDefs;
};

// ----------------------------------------------------------------
// Class:		FCommandLine
// Description:
//
//  cmd subcmd arg -s --long-switch --long-switch-with-value=foo
//
//  Commands are predefined words that not begin with a '-' symbol.
//  If the token is not one of the predefined commands it is
//  considered to be an Argument to the last command.
//
//  Switches comes in two forms, short and long. Short switches
//  always begins with a single '-' and consists of one character.
//  Long swtiches always begins with '--' and should be at least
//  two characters long. Both short and long switches can be
//  associated with a value by appending '=value' to the switch
//  statement without any spaces.
//
// ----------------------------------------------------------------
class FCommandLine
{
	struct LParsedCommand
	{
		int m_iDef;
		FArray<FStaticString> m_Arguments;
	};

public:
	// Register a switch definition before parsing, it must outlive the command line
	bool RegisterSwitch(const FCommandLineSwitchDef& Switch);
	// Parse command line using the registered switches
	bool Parse(int nArgs, const char** ppArgs, FArrayView<const FCommandLineCommandDef> CommandDefs = FArrayView<const FCommandLineCommandDef>());

	// Returns the number of parsed commands
	int GetNumCommands() const { return m_Commands.GetNum(); }
	// Returns an index to a command def and it's arguments as and out parameter
	int GetCommand(int iCommand, FArray<FStaticString>& rArguments) const;
	// Returns true if the switch was passed
	bool HasSwitch(const FCommandLineSwitchDef& Switch) const;
	// Sets rValue to the value of the switch and returns true if it was passed, otherwise leaves it untouched and returns false
	bool GetSwitchValue(const FCommandLineSwitchDef& Switch, FString& rValue) const;
	// Parses the switch as an integer into rValue and leaves it untouched if it was not passed or has no value (OPTIONAL_VALUE), returns false only for an invalid value which is logged
	bool ParseSwitchValue(const FCommandLineSwitchDef& Switch, int32& rValue, int32 Min, int32 Max) const;
	// Parses the switch as a finite float into rValue and leaves it untouched if it was not passed or has no value (OPTIONAL_VALUE), returns false only for an invalid value which is logged
	bool ParseSwitchValue(const FCommandLineSwitchDef& Switch, float32& rValue, float32 Min, float32 Max) const;
	// Returns the arguments that not belong to any command
	const FArray<FStaticString>& GetExecutableArguments() const { return m_ExeArguments; }
	// Returns the executable path
	FPath GetExeDirectoryPath() const { return m_ExeDirectoryPath; }

	// Utility function to print help about commands and switches
	void PrintHelp();

private:
	// Returns the index in m_Switches of the switch, or -1 if it was not passed, asserts if the switch is not registered or bRequireValue is set and the switch has neither REQUIRE_VALUE nor OPTIONAL_VALUE
	int FindPassedSwitch(const FCommandLineSwitchDef& Switch, bool bRequireValue) const;

private:
	FArrayView<const FCommandLineCommandDef> m_CommandDefs;
	FArray<const FCommandLineSwitchDef*> m_SwitchDefs;
	FArrayInplace<const FCommandLineSwitchDef*, 16, true> m_Switches;
	FArrayInplace<LParsedCommand, 4, true> m_Commands;
	FArray<FStaticString> m_ExeArguments;
	FArray<FString> m_SwitchValues;
	FPath m_ExeDirectoryPath;
};
