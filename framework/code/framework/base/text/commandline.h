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
// Description:	Switch definition
// ----------------------------------------------------------------
struct FCommandLineSwitchDef
{
	enum LFlag
	{
		HIDDEN = F_BIT(0),
		REQUIRE_VALUE = F_BIT(1),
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
	// Add switch definitions
	bool AddSwitches(const FCommandLineSwitchDef* pDefs, int nDefs);
	// Returns command definitions
	FArrayView<const FCommandLineCommandDef> GetCommandDefs() const;
	// Returns switch definitions
	FArrayView<const FCommandLineSwitchDef> GetSwitchDefs() const;

private:
	FArray<FCommandLineCommandDef> m_CommandDefs;
	FArray<FCommandLineSwitchDef> m_SwitchDefs;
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
	// Parse command line
	bool Parse(int nArgs, const char** ppArgs, FArrayView<const FCommandLineCommandDef> CommandDefs, FArrayView<const FCommandLineSwitchDef> SwitchDefs);
	// Parse command line with switches only
	bool Parse(int nArgs, const char** ppArgs, FArrayView<const FCommandLineSwitchDef> SwitchDefs);

	// Returns the number of parsed commands
	int GetNumCommands() const { return m_Commands.GetNum(); }
	// Returns an index to a command def and it's arguments as and out parameter
	int GetCommand(int iCommand, FArray<FStaticString>& rArguments) const;
	// Returns true if the specific switch was passed
	bool GetSwitch(int iSwitchDef, FString* pValue = nullptr) const;
	// Returns true if the specific long switch was passed
	bool GetSwitch(const char* pLongName, FString* pValue = nullptr) const;
	// Sets rValue to the integer value of the switch or to Default if it was not passed, an invalid value logs an error and returns false
	bool GetSwitchInt32(int iSwitchDef, int32& rValue, int32 Min, int32 Max, int32 Default) const;
	// Sets rValue to the finite float value of the switch or to Default if it was not passed, an invalid value logs an error and returns false
	bool GetSwitchFloat32(int iSwitchDef, float32& rValue, float32 Min, float32 Max, float32 Default) const;
	// Returns the arguments that not belong to any command
	void GetExecutableArguments(FArray<FStaticString>& rArguments) { rArguments = m_ExeArguments; }
	// Returns the executable path
	FPath GetExeDirectoryPath() const { return m_ExeDirectoryPath; }

	// Utility function to print help about commands and switches
	void PrintHelp();

private:
	FArrayView<const FCommandLineCommandDef> m_CommandDefs;
	FArrayView<const FCommandLineSwitchDef> m_SwitchDefs;
	FArrayInplace<const FCommandLineSwitchDef*, 16, true> m_Switches;
	FArrayInplace<LParsedCommand, 4, true> m_Commands;
	FArray<FStaticString> m_ExeArguments;
	FArray<FString> m_SwitchValues;
	FPath m_ExeDirectoryPath;
};
