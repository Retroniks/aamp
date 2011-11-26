// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: registryutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/io/file.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/registry.h>
#include <framework/base/adt/path.h>
#include <framework/base/sys/sys.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRegistryUtil
// Description:	Registry I/O, utility functions
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRegistryUtil
{
	enum LToken
	{
		T_IDENTIFIER			= F_BIT(0),
		T_PROPERTY_TYPE			= F_BIT(1),
		T_PROPERTY_VALUE		= F_BIT(2),
		T_CURLYBRACKET_BEGIN	= F_BIT(3),
		T_CURLYBRACKET_END		= F_BIT(4),
		T_ASSIGN_OPERATOR		= F_BIT(5),
		T_CONTAINER				= F_BIT(6),
		T_JOIN					= F_BIT(7),
		T_UNASSIGNED			= F_BIT(8)
	};

	struct LLoadContext
	{
		// Path to file. Needed for 'join' command to work with relative paths
		FString m_Path;
	};

	// Poor mans scanner
	class LScanner
	{
	public:
		LScanner() : m_iChar(0), m_LineNumber(0) { }

		bool ParseNext(FInputStream&);
		bool ParseNextLine(FInputStream&);
		LToken IdentifyToken(bool bIniFile) const;

		int GetLineNumber() const { return m_LineNumber; }
		const FString& GetOutput() const { return m_Output; }
		const FString& GetOutputPrev() const { return m_OutputPrev; }

	private:
		int m_iChar;
		int m_LineNumber;

		FString m_Line;
		FString m_Output;
		FString m_OutputPrev;
	};

public:
	FRegistryUtil();
	~FRegistryUtil();

	// .ini file
	static bool 	LoadINI(FInputStream&, FRegistryStr&);
	static bool 	SaveINI(FOutputStream&, const FRegistryStr&);

	static bool		LoadBinary(FInputStream&, FRegistry<>&);
	static bool		SaveBinary(FOutputStream&, const FRegistry<>&);

	static void		ConvertStringToHashKey(const FRegistryStr& In, FRegistry<>& rOut);
	static void		ConvertHashToStringKey(const FRegistry<>& In, FRegistryStr& rOut);

	static void		GenerateSequentialKey(FString&);

	template <typename T> static FString ReadWriteValue(FRegistry<T>&, const T& Key, const FString& DefaultValue);

	template <typename T> static bool LoadText(const FString& Filename, FRegistry<T>&, LLoadContext* pContext = 0x0);
	template <typename T> static bool LoadText(FInputStream&, FRegistry<T>&, LLoadContext* pContext = 0x0);
	template <typename T> static bool SaveText(FOutputStream&, const FRegistry<T>&, int Indentation = 0);

private:
	template <typename T> static bool DoJoin(FRegistry<T>&, const FString& Parameter, LLoadContext* pContext);

	static void		LoadText_ReportError(FInputStream&, const FString&, int LineNumber);
	static void		SaveText_NewLine(FOutputStream&, int Indentation = 0);

	static void		LoadBinaryProperty(FInputStream&, FProperty*);
	static void		SaveBinaryProperty(FOutputStream&, const FProperty*);

	static uint32	ms_SequentialKey;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadWriteValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
FString FRegistryUtil::ReadWriteValue(FRegistry<T>& rReg, const T& Key, const FString& DefaultValue)
{
	FString Value;

	if (rReg.GetValue(Key, Value))
		return Value;

	rReg.SetValue(Key, DefaultValue);
	return DefaultValue;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DoJoin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRegistryUtil::DoJoin(FRegistry<T>& rReg, const FString& Parameter, LLoadContext* pContext)
{
	if (rReg.IsContainerKeyUsed(Parameter))
	{
		// Join container from same registry
		const FRegistry<T>& Super = rReg.GetContainer(Parameter);
		rReg.Join(Super);

		return true;
	}
	else if (pContext)
	{
		// Join container from other registry file
		FString JoinFilename = pContext->m_Path + Parameter;

		if (FGetSystem()->FileExist(JoinFilename))
		{
			FRegistry<T> Super;
			if (LoadText(JoinFilename, Super, pContext))
				rReg.Join(Super);

			return true;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRegistryUtil::LoadText(const FString& Filename, FRegistry<T>& rReg, LLoadContext* pContext)
{
	LLoadContext Context;

	if (!pContext)
		pContext = &Context;

	FBlockFileReader File(Filename);
	pContext->m_Path = FPath(Filename).GetPath();

	return LoadText(File, rReg, pContext);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRegistryUtil::LoadText(FInputStream& rStream, FRegistry<T>& rReg, LLoadContext* pContext)
{
	if (!rStream.IsReady())
		return false;

	LScanner Scanner;

	FString LastIdentifier;
	FProperty::LType LastType;
	FArray<FRegistry<T>*> RegStack;

	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;

	int ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN;

	rReg.Clear();
	RegStack.PushBack(&rReg);

	while (Scanner.ParseNext(rStream))
	{
		Token = Scanner.IdentifyToken(false);

		if (!(ExpectedTokens & Token))
		{
			FString Error = FStringFormat("unexpected token '%s': expected 0x%X, got 0x%X", Scanner.GetOutput().GetPtr(), ExpectedTokens, Token);
			LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
			return false;
		}

		switch (Token)
		{
			case T_CONTAINER:
			{
				ExpectedTokens = T_IDENTIFIER | T_CURLYBRACKET_BEGIN;
				LastIdentifier = Scanner.GetOutput();
				break;
			}

			case T_IDENTIFIER:
			{
				ExpectedTokens = T_ASSIGN_OPERATOR | T_PROPERTY_VALUE | T_CURLYBRACKET_BEGIN;
				LastIdentifier = Scanner.GetOutput();
				break;
			}

			case T_PROPERTY_TYPE:
			{
				ExpectedTokens = T_IDENTIFIER;
				LastType = FProperty::GetTypeFromString(Scanner.GetOutput());
				if (LastType == FProperty::T_UNASSIGNED)
				{
					FString Error;
					Error.Format("unknown type '%s' used", Scanner.GetOutput().GetPtr());
					LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					return false;
				}
				break;
			}

			case T_PROPERTY_VALUE:
			{
				ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_CURLYBRACKET_END;

				FString ValueData = Scanner.GetOutput();
				ValueData.RemoveAll('"');

				if (LastToken == T_ASSIGN_OPERATOR || LastToken == T_IDENTIFIER)
				{
					FProperty* pProperty = FNew FProperty;
					RegStack.GetLast()->SetProperty(LastIdentifier, pProperty);

					if (!pProperty->SetValue(LastType, ValueData))
					{
						FString Error = FStringFormat("property value '%s' is not nice", ValueData.GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					}
				}
				else if (LastToken == T_JOIN)
				{
					if (!DoJoin(rReg, ValueData, pContext))
					{
						// Report error
						FString Error = FStringFormat("join: '%s' not found", ValueData.GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					}

				}
				break;
			}

			case T_CURLYBRACKET_BEGIN:
			{
				ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_CURLYBRACKET_END;

				if (LastToken == T_CONTAINER)
				{
					// If a key wasn't specified generate a key that is guaranteed to be sorted
					GenerateSequentialKey(LastIdentifier);
				}

				FRegistry<T> *pSubContainer = FNew FRegistry<T>;
				RegStack.GetLast()->SetContainer(LastIdentifier, pSubContainer);
				RegStack.PushBack(pSubContainer);

				break;
			}

			case T_CURLYBRACKET_END:
			{
				ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_CURLYBRACKET_END;

				if (RegStack.GetSize() <= 1)
				{
					LoadText_ReportError(rStream, "too many '}'?", Scanner.GetLineNumber());
					return false;
				}

				RegStack.PopBack();
				break;
			}

			case T_ASSIGN_OPERATOR:
			{
				ExpectedTokens = T_PROPERTY_VALUE;
				break;
			}

			case T_JOIN:
			{
				ExpectedTokens = T_PROPERTY_VALUE;
				break;
			}

			default:
				F_BREAKPOINT;
		}

		LastToken = Token;
	}

	if (RegStack.GetSize() > 1)
	{
		LoadText_ReportError(rStream, "unexpected end of file. missing '}'?", Scanner.GetLineNumber());
		return false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SaveText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRegistryUtil::SaveText(FOutputStream& rStream, const FRegistry<T>& Container, int Indentation)
{
	if (!rStream.IsReady())
		return false;

	bool bExtraNewline = false;

	// Write properties
	typename FRegistry<T>::LConstPropertyIterator PropertyIt = Container.GetPropertyIterator();

	while (PropertyIt)
	{
		FString ValueStr;
		const FProperty* pProperty = *PropertyIt;
		const char* pTypeStr = pProperty->GetTypeAsString();
		bool bValueOK = pProperty->GetValueAsString(ValueStr);
		F_ASSERT(bValueOK);

		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, pTypeStr);
		FStreamUtil::WriteString(rStream, " ");
		FStreamUtil::WriteString(rStream, PropertyIt.GetKey());
		FStreamUtil::WriteString(rStream, " \"");
		FStreamUtil::WriteString(rStream, ValueStr);
		FStreamUtil::WriteString(rStream, "\"");

		++PropertyIt;

		bExtraNewline = true;
	}

	// Write containers
	typename FRegistry<T>::LConstContainerIterator ContainerIt = Container.GetContainerIterator();

	if (bExtraNewline && Container.GetNumContainers() > 0)
		FStreamUtil::WriteNewLine(rStream);

	while (ContainerIt)
	{
		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "container " + ContainerIt.GetKey());
		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "{");

		SaveText(rStream, **ContainerIt, Indentation + 1);

		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "}");

		++ContainerIt;
	}

	return true;
}
