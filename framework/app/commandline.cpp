// ----------------------------------------------------------------
// File: commandline.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "commandline.h"

// ----------------------------------------------------------------
// Function:	FindCommandDeclIndex
// Description: N/A
// ----------------------------------------------------------------
static int FindCommandDeclIndex(const FStaticString& Name, const FCommandLine::LCommandDeclaration* pDecls, int nDecls)
{
	for (int i = 0; i < nDecls; i++)
	{
		if (Name == pDecls[i].m_pName)
			return i;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	FindSwitchDecl
// Description: N/A
// ----------------------------------------------------------------
static const FCommandLine::LSwitchDeclaration* FindSwitchDecl(const FStaticString& LongName, const FCommandLine::LSwitchDeclaration* pDecls, int nDecls)
{
	for (int i = 0; i < nDecls; i++)
	{
		if (pDecls[i].m_pLongName && LongName == pDecls[i].m_pLongName)
			return pDecls + i;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	FindSwitchDecl
// Description: N/A
// ----------------------------------------------------------------
static const FCommandLine::LSwitchDeclaration* FindSwitchDecl(char ShortName, const FCommandLine::LSwitchDeclaration* pDecls, int nDecls)
{
	for (int i = 0; i < nDecls; i++)
	{
		if (ShortName == pDecls[i].m_ShortName)
			return pDecls + i;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	Parse
// Description: N/A
// ----------------------------------------------------------------
bool FCommandLine::Parse(int nArgs, const char** ppArgs, const LDeclaration& Decl)
{
	m_pDecl = &Decl;
	m_Commands.Clear();
	m_Switches.Clear();
	m_SwitchValues.Clear();

	// First argument is always the executable name
	m_ExeDirectoryPath = FPath::FilenameConstruct(ppArgs[0]).GetDirectories();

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
			const LSwitchDeclaration* pSwitchDecl = nullptr;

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
					PrintError(FStringFormat("'%s' is not a valid switch syntax", pCmdLineArg));
					return false;
				}

				pSwitchDecl = FindSwitchDecl(SwitchName.GetPtr() + 2, m_pDecl->m_pSwitchDecls, m_pDecl->m_nSwitchDecls);
			}
			// Short switch
			else
			{
				if (SwitchName.GetLength() != 2)
				{
					PrintError(FStringFormat("'%s' is not a valid switch syntax", pCmdLineArg));
					return false;
				}

				pSwitchDecl = FindSwitchDecl(SwitchName[1], m_pDecl->m_pSwitchDecls, m_pDecl->m_nSwitchDecls);
			}

			// Check for unknown switch
			if (!pSwitchDecl)
			{
				PrintError(FStringFormat("'%s' is not a valid switch", pCmdLineArg));
				return false;
			}

			// Check for duplicate switches
			if (m_Switches.Find(pSwitchDecl) != -1)
			{
				PrintError(FStringFormat("switch '-%c' or '--%s' passed twice", pSwitchDecl->m_ShortName, pSwitchDecl->m_pLongName));
				return false;
			}

			if (!bValuePassed && pSwitchDecl->m_bRequiresValue)
			{
				PrintError(FStringFormat("switch '-%c' or '--%s' requires a value", pSwitchDecl->m_ShortName, pSwitchDecl->m_pLongName));
				return false;
			}

			m_Switches.PushBack(pSwitchDecl);
			m_SwitchValues.PushBack(SwitchValue);
		}
		// Command or Argument
		else
		{
			const int iCommandDecl = FindCommandDeclIndex(pCmdLineArg, m_pDecl->m_pCommandDecls, m_pDecl->m_nCommandDecls);
			if (iCommandDecl >= 0)
			{
				m_Commands.Expand(1);
				LParsedCommand& rCommand = m_Commands.GetLast();
				rCommand.m_iDecl = iCommandDecl;
			}
			else
			{
				// Argument
				if (m_Commands.GetLength() > 0)
					m_Commands.GetLast().m_Arguments.PushBack(pCmdLineArg);
				else
					m_ExeArguments.PushBack(pCmdLineArg);
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	GetCommand
// Description: N/A
// ----------------------------------------------------------------
int FCommandLine::GetCommand(int iCommand, FArray<FStaticString>& rArguments) const
{
	if (m_Commands.IsValidIndex(iCommand))
	{
		rArguments = m_Commands[iCommand].m_Arguments;
		return m_Commands[iCommand].m_iDecl;
	}

	return -1;
}

// ----------------------------------------------------------------
// Function:	GetSwitch
// Description: N/A
// ----------------------------------------------------------------
bool FCommandLine::GetSwitch(int iSwitchDecl, FString* pValue) const
{
	const int iSwitch = m_Switches.Find(m_pDecl->m_pSwitchDecls + iSwitchDecl);

	if (iSwitch != -1 && pValue != nullptr)
		*pValue = m_SwitchValues[iSwitch];

	return iSwitch != -1;
}

// ----------------------------------------------------------------
// Function:	PrintError
// Description: N/A
// ----------------------------------------------------------------
void FCommandLine::PrintError(const FString& Message)
{
	FLog::Print("ERROR: %s\n", Message.GetPtr());
}

// ----------------------------------------------------------------
// Function:	PrintHelp
// Description: N/A
// ----------------------------------------------------------------
void FCommandLine::PrintHelp()
{
	FString DescriptionString;

	// Print command help
	if (m_pDecl->m_nCommandDecls > 0)
	{
		FLog::Print("Commands:\n");

		for (int i = 0; i < m_pDecl->m_nCommandDecls; i++)
		{
			const LCommandDeclaration& Command = m_pDecl->m_pCommandDecls[i];

			FLog::Print("  %-30s%s\n", Command.m_pName, Command.m_pHelp);
		}
	}

	// Print switch help
	if (m_pDecl->m_nSwitchDecls > 0)
	{
		if (m_pDecl->m_nCommandDecls > 0)
			FLog::Print("\n");

		FLog::Print("Switches:\n");

		for (int i = 0; i < m_pDecl->m_nSwitchDecls; i++)
		{
			const LSwitchDeclaration& Switch = m_pDecl->m_pSwitchDecls[i];

			DescriptionString.Clear();

			if (Switch.m_pLongName)
			{
				if (Switch.m_bRequiresValue)
					DescriptionString += FStringFormat("--%s=<val>", Switch.m_pLongName);
				else
					DescriptionString += FStringFormat("--%s", Switch.m_pLongName);
			}

			if (Switch.m_ShortName)
			{
				if (Switch.m_pLongName)
					DescriptionString += ", ";

				if (Switch.m_bRequiresValue && !Switch.m_pLongName)
					DescriptionString += FStringFormat("-%c=<val>", Switch.m_ShortName);
				else
					DescriptionString += FStringFormat("-%c", Switch.m_ShortName);
			}

			FLog::Print("  %-30s%s\n", DescriptionString.GetPtr(), Switch.m_pHelp);
		}
	}
}
