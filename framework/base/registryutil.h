// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: registryutil.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_REGISTRYUTIL
#define FRAMEWORK_REGISTRYUTIL

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/string.h>
#include <framework/base/stream.h>
#include <framework/base/streamutil.h>
#include <framework/base/registry.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRegistryUtil
// Description:	Registry I/O, utility functions
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRegistryUtil
{
	enum EToken
	{
		T_IDENTIFIER			= F_BIT(0),
		T_PROPERTY_TYPE			= F_BIT(1),
		T_PROPERTY_VALUE		= F_BIT(2),
		T_CURLYBRACKET_BEGIN	= F_BIT(3),
		T_CURLYBRACKET_END		= F_BIT(4),
		T_ASSIGN_OPERATOR		= F_BIT(5),
		T_CONTAINER				= F_BIT(6),
		T_JOIN					= F_BIT(7),
		T_JOIN_FILE				= F_BIT(8),
		T_UNASSIGNED			= F_BIT(9)
	};

	// Poor mans scanner
	class FScanner
	{
	public:
		FScanner() : m_iChar(0), m_LineNumber(0) { }

		bool ParseNext(FInputStream &);
		bool ParseNextLine(FInputStream &);
		EToken IdentifyToken(bool bIniFile) const;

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
	static bool 	LoadINI(FInputStream &, FRegistryStr &);
	static bool 	SaveINI(FOutputStream &, const FRegistryStr &);

	static bool		LoadBinary(FInputStream &, FRegistry<> &);
	static bool		SaveBinary(FOutputStream &, const FRegistry<> &);

	static void		ConvertStringToHashKey(const FRegistryStr &In, FRegistry<> &rOut);
	static void		ConvertHashToStringKey(const FRegistry<> &In, FRegistry<FString> &rOut);

	template <typename T> static bool LoadText(FInputStream &, FRegistry<T> &);
	template <typename T> static bool SaveText(FOutputStream &, const FRegistry<T> &, int Indentation = 0);

private:
	static void		LoadText_ReportError(FInputStream &, const FString &, int LineNumber);
	static void		SaveText_NewLine(FOutputStream &, int Indentation = 0);

	static void		LoadBinaryProperty(FInputStream &, FProperty *);
	static void		SaveBinaryProperty(FOutputStream &, const FProperty *);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadText
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRegistryUtil::LoadText(FInputStream &rStream, FRegistry<T> &rReg)
{
	if (!rStream.IsReady())
		return false;

	FScanner Scanner;

	FString LastIdentifier;
	FProperty::EType LastType;
	FArray<FString> JoinList;
	FArray<FRegistry<T>*> RegStack;

	EToken Token = T_UNASSIGNED;
	EToken LastToken = T_UNASSIGNED;

	int ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE;
	int GeneratedKey = 0;

	rReg.Clear();
	RegStack.PushBack(&rReg);

	while (Scanner.ParseNext(rStream))
	{
		Token = Scanner.IdentifyToken(false); 

		if (!(ExpectedTokens & Token))
		{
			FString Error;
			Error.Format("unexpected token '%s': expected 0x%X, got 0x%X", Scanner.GetOutput().GetPtr(), ExpectedTokens, Token);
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
				ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_CURLYBRACKET_END;

				FString ValueData = Scanner.GetOutput();
				ValueData.RemoveAll('"');

				if (LastToken == T_ASSIGN_OPERATOR || LastToken == T_IDENTIFIER)
				{
					FProperty *pProperty = FNew FProperty;
					RegStack.GetLast()->SetProperty(LastIdentifier, pProperty);

					if (!pProperty->SetValue(LastType, ValueData))
					{
						FString Error;
						Error.Format("property value '%s' is not nice", ValueData.GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					}
				}
				else if (LastToken == T_JOIN_FILE)
				{
					F_ASSERT2(0, "join_file not yet implemented");
				}
				else if (LastToken == T_JOIN)
				{
					JoinList.PushBack(ValueData);
				}
				break;
			}

			case T_CURLYBRACKET_BEGIN:
			{
				ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_CURLYBRACKET_END;

				if (LastToken == T_CONTAINER)
				{
					// If a key wasn't specified generate a key that is guaranteed to be sorted
					LastIdentifier.Format("%.8i", GeneratedKey++);
				}

				FRegistry<T> *pSubContainer = FNew FRegistry<T>;
				RegStack.GetLast()->SetContainer(LastIdentifier, pSubContainer);
				RegStack.PushBack(pSubContainer);

				break;
			}

			case T_CURLYBRACKET_END:
			{
				ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_CURLYBRACKET_END;

				if (RegStack.GetSize() <= 1)
				{
					FString Error;
					Error.Format("too many '}'?");
					LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					return false;
				}

				for (int i = 0; i < JoinList.GetSize(); i++)
				{
					if (rReg.IsContainerKeyUsed(JoinList[i]))
					{
						const FRegistry<T> &BaseContainer = rReg.GetContainer(JoinList[i]);
						rReg.Join(BaseContainer);
					}
					else
						LoadText_ReportError(rStream, "join: Container not found", Scanner.GetLineNumber());
				}

				JoinList.Clear();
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

			case T_JOIN_FILE:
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
bool FRegistryUtil::SaveText(FOutputStream &rStream, const FRegistry<T> &Container, int Indentation)
{
	if (!rStream.IsReady())
		return false;

	bool bExtraNewline = false;

	// Write properties
	typename FRegistry<T>::FConstPropertyIterator PropertyIt = Container.GetPropertyIterator();

	while (PropertyIt)
	{
		FString ValueStr;
		const FProperty* pProperty = *PropertyIt;
		const char *pTypeStr = pProperty->GetTypeAsString();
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
	typename FRegistry<T>::FConstContainerIterator ContainerIt = Container.GetContainerIterator();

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

#endif
