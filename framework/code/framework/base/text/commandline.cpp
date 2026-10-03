// ----------------------------------------------------------------
// File: commandline.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "commandline.h"

// ----------------------------------------------------------------
// Function:	FindCommandDefIndex
// Description:	N/A
// ----------------------------------------------------------------
static int FindCommandDefIndex(const FStaticString& Name, const FCommandLineCommandDef* pDefs, int nDefs)
{
	for (int i = 0; i < nDefs; i++)
	{
		if (Name == pDefs[i].m_pName)
			return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	CommandHasChildren
// Description:	Returns true when another command is grouped under this command
// ----------------------------------------------------------------
static bool CommandHasChildren(const FCommandLineCommandDef* pDefs, int nDefs, const char* pParentName)
{
	for (int i = 0; i < nDefs; i++)
	{
		if (pDefs[i].m_pParentName != nullptr && FStringTools::Compare(pDefs[i].m_pParentName, pParentName) == 0)
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	PrintCommandDef
// Description:	N/A
// ----------------------------------------------------------------
static void PrintCommandDef(const FCommandLineCommandDef& Command)
{
	FLog::Print("  %-30s%s\n", Command.m_pName, Command.m_pHelp);
}

// ----------------------------------------------------------------
// Function:	FindSwitchDef
// Description:	N/A
// ----------------------------------------------------------------
static const FCommandLineSwitchDef* FindSwitchDef(const FStaticString& LongName, const FCommandLineSwitchDef* pDefs, int nDefs)
{
	for (int i = 0; i < nDefs; i++)
	{
		if (pDefs[i].m_pLongName && LongName == pDefs[i].m_pLongName)
			return pDefs + i;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FindSwitchDef
// Description:	N/A
// ----------------------------------------------------------------
static const FCommandLineSwitchDef* FindSwitchDef(char ShortName, const FCommandLineSwitchDef* pDefs, int nDefs)
{
	for (int i = 0; i < nDefs; i++)
	{
		if (ShortName == pDefs[i].m_ShortName)
			return pDefs + i;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FormatSwitchWithValue
// Description:	Returns the switch as it is passed on the command line, with the long name when it has one
// ----------------------------------------------------------------
static FString FormatSwitchWithValue(const FCommandLineSwitchDef& Switch, const char* pValue)
{
	if (Switch.m_pLongName != nullptr)
		return FStringFormat("--%s=%s", Switch.m_pLongName, pValue);

	return FStringFormat("-%c=%s", Switch.m_ShortName, pValue);
}

// ----------------------------------------------------------------
// Function:	Parse
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLine::Parse(int nArgs, const char** ppArgs, FArrayView<const FCommandLineCommandDef> CommandDefs, FArrayView<const FCommandLineSwitchDef> SwitchDefs)
{
	m_CommandDefs = CommandDefs;
	m_SwitchDefs = SwitchDefs;
	m_Commands.Clear();
	m_Switches.Clear();
	m_SwitchValues.Clear();
	m_ExeArguments.Clear();

	// First argument is always the executable name
	m_ExeDirectoryPath = FPath::ConstructFilename(ppArgs[0]).GetDirectories();

	// Parse command line
	FString SwitchName;
	FString SwitchValue;

	for (int iArg = 1; iArg < nArgs; iArg++)
	{
		const char* pCmdLineArg = ppArgs[iArg];
		const int CmdLineArgLength = FStringTools::Length(pCmdLineArg);

		// Switch
		if (CmdLineArgLength >= 1 && pCmdLineArg[0] == '-')
		{
			const FCommandLineSwitchDef* pSwitchDef = nullptr;

			const int ValueSeparatorPos = FStringTools::Find(pCmdLineArg, '=');
			const bool bValuePassed = ValueSeparatorPos != -1;

			if (bValuePassed)
			{
				SwitchName = FString(pCmdLineArg, ValueSeparatorPos);
				SwitchValue = FString(pCmdLineArg + ValueSeparatorPos + 1, CmdLineArgLength - ValueSeparatorPos - 1);
			}
			else
			{
				SwitchName = pCmdLineArg;
				SwitchValue.Clear();
			}

			// Long switch
			if (SwitchName.GetLength() >= 2 && SwitchName[1] == '-')
			{
				if (SwitchName.GetLength() < 4)
				{
					FLog::Error("'%s' is not a valid switch syntax", pCmdLineArg);
					return false;
				}

				pSwitchDef = FindSwitchDef(SwitchName.GetPtr() + 2, m_SwitchDefs.GetPtr(), m_SwitchDefs.GetNum());
			}
			// Short switch
			else
			{
				if (SwitchName.GetLength() != 2)
				{
					FLog::Error("'%s' is not a valid switch syntax", pCmdLineArg);
					return false;
				}

				pSwitchDef = FindSwitchDef(SwitchName[1], m_SwitchDefs.GetPtr(), m_SwitchDefs.GetNum());
			}

			// Check for unknown switch
			if (!pSwitchDef)
			{
				FLog::Error("'%s' is not a valid switch", pCmdLineArg);
				return false;
			}

			// Check for duplicate switches
			if (m_Switches.Find(pSwitchDef).IsValid())
			{
				FLog::Error("switch '%s' passed twice", pCmdLineArg);
				return false;
			}

			if (!bValuePassed && (pSwitchDef->m_Flags & FCommandLineSwitchDef::REQUIRE_VALUE))
			{
				FLog::Error("switch '%s' requires a value", pCmdLineArg);
				return false;
			}

			m_Switches.PushBack(pSwitchDef);
			m_SwitchValues.PushBack(SwitchValue);
		}
		// Command or Argument
		else
		{
			const int iCommandDef = FindCommandDefIndex(pCmdLineArg, m_CommandDefs.GetPtr(), m_CommandDefs.GetNum());
			if (iCommandDef >= 0)
			{
				m_Commands.Expand(1);
				LParsedCommand& rCommand = m_Commands.GetLast();
				rCommand.m_iDef = iCommandDef;
			}
			else
			{
				// Argument
				if (m_Commands.GetNum() > 0)
					m_Commands.GetLast().m_Arguments.PushBack(pCmdLineArg);
				else
					m_ExeArguments.PushBack(pCmdLineArg);
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Parse
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLine::Parse(int nArgs, const char** ppArgs, FArrayView<const FCommandLineSwitchDef> SwitchDefs)
{
	return Parse(nArgs, ppArgs, FArrayView<const FCommandLineCommandDef>(), SwitchDefs);
}

// ----------------------------------------------------------------
// Function:	GetCommand
// Description:	N/A
// ----------------------------------------------------------------
int FCommandLine::GetCommand(int iCommand, FArray<FStaticString>& rArguments) const
{
	if (m_Commands.IsValidIndex(iCommand))
	{
		rArguments = m_Commands[iCommand].m_Arguments;
		return m_Commands[iCommand].m_iDef;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	GetSwitch
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLine::GetSwitch(int iSwitchDef, FString* pValue) const
{
	const auto iSwitch = m_Switches.Find(m_SwitchDefs.GetPtr() + iSwitchDef);

	if (iSwitch.IsValid() && pValue != nullptr)
		*pValue = m_SwitchValues[*iSwitch];

	return iSwitch.IsValid();
}

// ----------------------------------------------------------------
// Function:	GetSwitch
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLine::GetSwitch(const char* pLongName, FString* pValue) const
{
	for (int iSwitch = 0; iSwitch < m_Switches.GetNum(); iSwitch++)
	{
		const FCommandLineSwitchDef* pSwitch = m_Switches[iSwitch];
		if (pSwitch->m_pLongName != nullptr && FStringTools::Compare(pSwitch->m_pLongName, pLongName) == 0)
		{
			if (pValue != nullptr)
				*pValue = m_SwitchValues[iSwitch];

			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetSwitchInt32
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLine::GetSwitchInt32(int iSwitchDef, int32& rValue, int32 Min, int32 Max, int32 Default) const
{
	FString Value;
	if (GetSwitch(iSwitchDef, &Value))
	{
		int32 Parsed = 0;
		const char* pEnd = nullptr;
		if (FStringTools::ParseInt32Prefix(Value.GetPtr(), Parsed, pEnd) && *pEnd == '\0' && Parsed >= Min && Parsed <= Max)
		{
			rValue = Parsed;
			return true;
		}
		else
		{
			FLog::Error("'%s' is not a valid value, expected a number from %d to %d", FormatSwitchWithValue(m_SwitchDefs[iSwitchDef], Value.GetPtr()).GetPtr(), Min, Max);
			return false;
		}
	}

	rValue = Default;

	return true;
}

// ----------------------------------------------------------------
// Function:	GetSwitchFloat32
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLine::GetSwitchFloat32(int iSwitchDef, float32& rValue, float32 Min, float32 Max, float32 Default) const
{
	FString Value;
	if (GetSwitch(iSwitchDef, &Value))
	{
		float32 Parsed = 0.0f;
		const char* pEnd = nullptr;
		if (FStringTools::ParseFloat32Prefix(Value.GetPtr(), Parsed, pEnd) && *pEnd == '\0' && Parsed >= Min && Parsed <= Max)
		{
			rValue = Parsed;
			return true;
		}
		else
		{
			FLog::Error("'%s' is not a valid value, expected a number from %g to %g", FormatSwitchWithValue(m_SwitchDefs[iSwitchDef], Value.GetPtr()).GetPtr(), float64(Min), float64(Max));
			return false;
		}
	}

	rValue = Default;

	return true;
}

// ----------------------------------------------------------------
// Function:	PrintHelp
// Description:	N/A
// ----------------------------------------------------------------
void FCommandLine::PrintHelp()
{
	FString DescriptionString;
	bool bPrintedCommands = false;

	// Print command help
	if (m_CommandDefs.IsNonEmpty())
	{
		FLog::Print("Commands:\n");

		for (int i = 0; i < m_CommandDefs.GetNum(); i++)
		{
			const FCommandLineCommandDef& Command = m_CommandDefs[i];
			if (Command.m_pParentName == nullptr)
			{
				PrintCommandDef(Command);
				bPrintedCommands = true;
			}
		}

		for (int i = 0; i < m_CommandDefs.GetNum(); i++)
		{
			const FCommandLineCommandDef& ParentCommand = m_CommandDefs[i];
			if (ParentCommand.m_pParentName != nullptr || !CommandHasChildren(m_CommandDefs.GetPtr(), m_CommandDefs.GetNum(), ParentCommand.m_pName))
				continue;

			FLog::Print("\n%s subcommands:\n", ParentCommand.m_pName);

			for (int j = 0; j < m_CommandDefs.GetNum(); j++)
			{
				const FCommandLineCommandDef& Command = m_CommandDefs[j];
				if (Command.m_pParentName != nullptr && FStringTools::Compare(Command.m_pParentName, ParentCommand.m_pName) == 0)
					PrintCommandDef(Command);
			}

			bPrintedCommands = true;
		}
	}

	// Print switch help
	if (m_SwitchDefs.IsNonEmpty())
	{
		if (bPrintedCommands)
			FLog::Print("\n");

		FLog::Print("Switches:\n");

		for (int i = 0; i < m_SwitchDefs.GetNum(); i++)
		{
			const FCommandLineSwitchDef& Switch = m_SwitchDefs[i];

			if (Switch.m_Flags & FCommandLineSwitchDef::HIDDEN)
				continue;

			DescriptionString.Clear();

			if (Switch.m_pLongName)
			{
				if (Switch.m_Flags & FCommandLineSwitchDef::REQUIRE_VALUE)
					DescriptionString += FStringFormat("--%s=<val>", Switch.m_pLongName);
				else
					DescriptionString += FStringFormat("--%s", Switch.m_pLongName);
			}

			if (Switch.m_ShortName)
			{
				if (Switch.m_pLongName)
					DescriptionString += ", ";

				if ((Switch.m_Flags & FCommandLineSwitchDef::REQUIRE_VALUE) && !Switch.m_pLongName)
					DescriptionString += FStringFormat("-%c=<val>", Switch.m_ShortName);
				else
					DescriptionString += FStringFormat("-%c", Switch.m_ShortName);
			}

			FLog::Print("  %-30s%s\n", DescriptionString.GetPtr(), Switch.m_pHelp);
		}
	}
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FCommandLineDefCollector::Clear()
{
	m_CommandDefs.Clear();
	m_SwitchDefs.Clear();
}

// ----------------------------------------------------------------
// Function:	AddCommands
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLineDefCollector::AddCommands(const FCommandLineCommandDef* pDefs, int nDefs)
{
	for (int iDef = 0; iDef < nDefs; iDef++)
	{
		const FCommandLineCommandDef& Def = pDefs[iDef];

		for (int iExisting = 0; iExisting < m_CommandDefs.GetNum(); iExisting++)
		{
			if (FStringTools::Compare(m_CommandDefs[iExisting].m_pName, Def.m_pName) == 0)
			{
				FLog::Error("command '%s' defined twice", Def.m_pName);
				return false;
			}
		}

		m_CommandDefs.PushBack(Def);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	AddSwitches
// Description:	N/A
// ----------------------------------------------------------------
bool FCommandLineDefCollector::AddSwitches(const FCommandLineSwitchDef* pDefs, int nDefs)
{
	for (int iDef = 0; iDef < nDefs; iDef++)
	{
		const FCommandLineSwitchDef& Def = pDefs[iDef];

		for (int iExisting = 0; iExisting < m_SwitchDefs.GetNum(); iExisting++)
		{
			const FCommandLineSwitchDef& Existing = m_SwitchDefs[iExisting];
			if (Def.m_pLongName != nullptr && Existing.m_pLongName != nullptr && FStringTools::Compare(Existing.m_pLongName, Def.m_pLongName) == 0)
			{
				FLog::Error("switch '--%s' defined twice", Def.m_pLongName);
				return false;
			}

			if (Def.m_ShortName != 0 && Existing.m_ShortName == Def.m_ShortName)
			{
				FLog::Error("switch '-%c' defined twice", Def.m_ShortName);
				return false;
			}
		}

		m_SwitchDefs.PushBack(Def);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	GetCommandDefs
// Description:	N/A
// ----------------------------------------------------------------
FArrayView<const FCommandLineCommandDef> FCommandLineDefCollector::GetCommandDefs() const
{
	return FArrayView<const FCommandLineCommandDef>(m_CommandDefs);
}

// ----------------------------------------------------------------
// Function:	GetSwitchDefs
// Description:	N/A
// ----------------------------------------------------------------
FArrayView<const FCommandLineSwitchDef> FCommandLineDefCollector::GetSwitchDefs() const
{
	return FArrayView<const FCommandLineSwitchDef>(m_SwitchDefs);
}
