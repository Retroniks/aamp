// ----------------------------------------------------------------
// File: propertyutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/file.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/io/filesystem.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/propertytree.h>
#include <framework/base/math/rect.h>
#include <framework/base/math/margin.h>

// ----------------------------------------------------------------
// Class:		FPropertyUtil
// Description:	Registry I/O, utility functions
// ----------------------------------------------------------------
class FPropertyUtil
{
	enum LToken
	{
		T_IDENTIFIER			= F_BIT(0),
		T_PROPERTY_TYPE			= F_BIT(1),
		T_PROPERTY_VALUE		= F_BIT(2),
		T_CURLYBRACKET_BEGIN	= F_BIT(3),
		T_CURLYBRACKET_END		= F_BIT(4),
		T_ASSIGN_OPERATOR		= F_BIT(5),
		T_CHILD					= F_BIT(6),
		T_INHERIT				= F_BIT(7),
		T_INHERIT_FILE			= F_BIT(8),
		T_UNASSIGNED			= F_BIT(9)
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
	FPropertyUtil();
	~FPropertyUtil();

	// Load INI text file
	static bool LoadINI(FInputStream&, FPropertyTreeStringKey&);
	// Save INI text file
	static bool SaveINI(FOutputStream&, const FPropertyTreeStringKey&);

	// Load binary property tree
	static bool LoadBinary(FInputStream&, FPropertyTreeHashKey&);
	// Save binary property tree
	static bool SaveBinary(FOutputStream&, const FPropertyTreeHashKey&);

	// Convert string keys to hash keys
	static void ConvertStringToHashKey(const FPropertyTreeStringKey& In, FPropertyTreeHashKey& rOut);
	// Convert hash keys to string keys
	static void ConvertHashToStringKey(const FPropertyTreeHashKey& In, FPropertyTreeStringKey& rOut);

	// Load text property tree
	template <typename T> static bool LoadText(const FString& Filename, FPropertyTree<T>&, LLoadContext* pContext = nullptr);
	// Load text property tree
	template <typename T> static bool LoadText(FInputStream&, FPropertyTree<T>&, LLoadContext* pContext = nullptr);
	// Save text property tree
	template <typename T> static bool SaveText(const FString& Filename, const FPropertyTree<T>&, int Indentation = 0);
	// Save text property tree
	template <typename T> static bool SaveText(FOutputStream&, const FPropertyTree<T>&, int Indentation = 0);

	// Gets a value from the property tree if it exists, otherwise the default value is set in the property tree and returned
	template <typename T, typename T2> static T2 GetAndSetValue(FPropertyTree<T>&, const T& Key, const T2& DefaultValue);

	// Parse a rect property
	template <typename T, typename T2> static FRect<T2> ParseRect(const FPropertyTree<T>&, const T& Key, const FRect<T2>& Default);
	// Parse a margin property
	template <typename T, typename T2> static FMargin<T2> ParseMargin(const FPropertyTree<T>&, const T& Key, const FMargin<T2>& Default);

private:
	template <typename T> static bool DoJoin(const FArray<FPropertyTree<T>*>& Stack, const FString& Key);
	template <typename T> static bool DoJoinFile(FPropertyTree<T>&, const FString& Filename, LLoadContext* pContext);

	static void SaveText_NewLine(FOutputStream&, int Indentation = 0);
	static void LoadText_ReportError(FInputStream&, const FString&, int LineNumber);

	static void LoadBinaryProperty(FInputStream&, FProperty*);
	static void SaveBinaryProperty(FOutputStream&, const FProperty*);

	static uint32 ms_SequentialKey;
};

// ----------------------------------------------------------------
// Function:	GetAndSetValue
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename T2>
T2 FPropertyUtil::GetAndSetValue(FPropertyTree<T>& rProperties, const T& Key, const T2& DefaultValue)
{
	T2 Value;

	if (rProperties.GetValue(Key, Value))
		return Value;

	rProperties.SetValue(Key, DefaultValue);
	return DefaultValue;
}

// ----------------------------------------------------------------
// Function:	ParseRect
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename T2>
FRect<T2> FPropertyUtil::ParseRect(const FPropertyTree<T>& Properties, const T& Key, const FRect<T2>& Default)
{
	if (Properties.IsPropertyKeyUsed(Key))
	{
		const FProperty& Property = Properties.GetProperty(Key);

		if (Property.GetType() == FProperty::T_VEC4)
		{
			vec4 Value;
			Property.GetValue(Value);
			return FRect<T2>::PositionConstruct((T2)Value[0], (T2)Value[1], (T2)Value[2], (T2)Value[3]);
		}
		else
			F_ASSERT2(false, "Rect properties have to use vec4 type");
	}

	return Default;
}

// ----------------------------------------------------------------
// Function:	ParseMargin
// Description: N/A
// ----------------------------------------------------------------
template <typename T, typename T2>
FMargin<T2> FPropertyUtil::ParseMargin(const FPropertyTree<T>& Properties, const T& Key, const FMargin<T2>& Default)
{
	if (Properties.IsPropertyKeyUsed(Key))
	{
		const FProperty& Property = Properties.GetProperty(Key);

		if (Property.GetType() == FProperty::T_INT32)
		{
			// Uniform margin
			int32 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value);
		}
		else if (Property.GetType() == FProperty::T_FLOAT32)
		{
			// Uniform margin
			fp32 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value);
		}
		else if (Property.GetType() == FProperty::T_VEC2)
		{
			// Horizontal and vertical margin
			vec2 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value[0], (T2)Value[1]);
		}
		else if (Property.GetType() == FProperty::T_VEC4)
		{
			// Margin with individual spacing
			vec4 Value;
			Property.GetValue(Value);
			return FMargin<T2>((T2)Value[0], (T2)Value[1], (T2)Value[2], (T2)Value[3]);
		}
		else if (Property.GetType() == FProperty::T_STRING)
		{
			return FMargin<T2>(Property.m_Value_pString);
		}
		else
			F_ASSERT2(false, "Margin properties have to use int/float/vec2/vec4 types");
	}

	return Default;
}

// ----------------------------------------------------------------
// Function:	DoJoin
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::DoJoin(const FArray<FPropertyTree<T>*>& Stack, const FString& Key)
{
	for (int i = Stack.GetLength() - 2; i >= 0; i--)
	{
		if (Stack[i]->IsContainerKeyUsed(Key))
		{
			const FPropertyTree<T>& Super = Stack[i]->GetContainer(Key);
			Stack.GetLast()->Join(Super);
	
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	DoJoinFile
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::DoJoinFile(FPropertyTree<T>& rProperties, const FString& Filename, LLoadContext* pContext)
{
	// Join child from other registry file
	FString JoinFilename = pContext->m_Path + Filename;

	if (FFileSystem::FileExist(JoinFilename))
	{
		FPropertyTree<T> Super;
		if (LoadText(JoinFilename, Super, pContext))
			rProperties.Join(Super);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	LoadText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::LoadText(const FString& Filename, FPropertyTree<T>& rProperties, LLoadContext* pContext)
{
	LLoadContext Context;

	if (!pContext)
		pContext = &Context;

	FBlockFileReader File(Filename);
	pContext->m_Path = FPath::FilenameConstruct(Filename).GetDirectories();

	return LoadText(File, rProperties, pContext);
}

// ----------------------------------------------------------------
// Function:	LoadText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::LoadText(FInputStream& rStream, FPropertyTree<T>& rProperties, LLoadContext* pContext)
{
	if (!rStream.IsReady())
		return false;

	LScanner Scanner;

	FString LastIdentifier;
	FProperty::LType LastType;
	FArray<FPropertyTree<T>*> RegStack;

	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;

	int ExpectedTokens = T_CHILD | T_PROPERTY_TYPE | T_INHERIT | T_INHERIT_FILE;

	rProperties.Clear();
	RegStack.PushBack(&rProperties);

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
			case T_CHILD:
			{
				ExpectedTokens = T_IDENTIFIER | T_CURLYBRACKET_BEGIN;
				LastIdentifier = Scanner.GetOutput();
				break;
			}

			case T_IDENTIFIER:
			{
				ExpectedTokens = T_PROPERTY_VALUE | T_CURLYBRACKET_BEGIN;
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
				ExpectedTokens = T_CHILD | T_PROPERTY_TYPE | T_INHERIT | T_INHERIT_FILE | T_CURLYBRACKET_END;

				FString ValueData = Scanner.GetOutput();
				ValueData.RemoveAll('"');

				if (LastToken == T_IDENTIFIER)
				{
					FProperty* pProperty = FNew FProperty;
					RegStack.GetLast()->SetProperty(LastIdentifier, pProperty);

					if (!pProperty->SetValue(LastType, ValueData))
					{
						FString Error = FStringFormat("property value '%s' is erroneous", ValueData.GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					}
				}
				else if (LastToken == T_INHERIT)
				{
					if (!DoJoin(RegStack, ValueData))
					{
						// Report error
						FString Error = FStringFormat("join: '%s' not found", ValueData.GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					}
				}
				else if (LastToken == T_INHERIT_FILE)
				{
					if (!DoJoinFile(*RegStack.GetLast(), ValueData, pContext))
					{
						// Report error
						FString Error = FStringFormat("joinfile: '%s' not found", ValueData.GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
					}
				}
				break;
			}

			case T_CURLYBRACKET_BEGIN:
			{
				ExpectedTokens = T_CHILD | T_PROPERTY_TYPE | T_INHERIT | T_INHERIT_FILE | T_CURLYBRACKET_END;

				T Key(LastIdentifier);

				if (LastToken == T_CHILD)
				{
					// If a key wasn't specified generate a key that is guaranteed to be sorted
					Key = T::GenerateSequential(ms_SequentialKey++);
				}

				FPropertyTree<T>* pSubContainer = FNew FPropertyTree<T>;
				RegStack.GetLast()->SetContainer(Key, pSubContainer);
				RegStack.PushBack(pSubContainer);

				break;
			}

			case T_CURLYBRACKET_END:
			{
				ExpectedTokens = T_CHILD | T_PROPERTY_TYPE | T_INHERIT | T_INHERIT_FILE | T_CURLYBRACKET_END;

				if (RegStack.GetLength() <= 1)
				{
					LoadText_ReportError(rStream, "too many '}'?", Scanner.GetLineNumber());
					return false;
				}

				RegStack.PopBack();
				break;
			}

			case T_INHERIT:
			case T_INHERIT_FILE:
			{
				ExpectedTokens = T_PROPERTY_VALUE;
				break;
			}

			default:
				F_BREAKPOINT;
		}

		LastToken = Token;
	}

	if (RegStack.GetLength() > 1)
	{
		LoadText_ReportError(rStream, "unexpected end of file. missing '}'?", Scanner.GetLineNumber());
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	SaveText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::SaveText(const FString& Filename, const FPropertyTree<T>& Container, int Indentation)
{
	FFileWriter File(Filename);
	return SaveText(File, Container, Indentation);
}

// ----------------------------------------------------------------
// Function:	SaveText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::SaveText(FOutputStream& rStream, const FPropertyTree<T>& Container, int Indentation)
{
	if (!rStream.IsReady())
		return false;

	bool bExtraNewline = false;

	// Write properties
	typename FPropertyTree<T>::LConstPropertyIterator PropertyIt = Container.GetPropertyIterator();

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
	typename FPropertyTree<T>::LConstContainerIterator ContainerIt = Container.GetContainerIterator();

	if (bExtraNewline && Container.GetNumContainers() > 0)
		FStreamUtil::WriteNewLine(rStream);

	while (ContainerIt)
	{
		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "child " + ContainerIt.GetKey());
		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "{");

		SaveText(rStream, **ContainerIt, Indentation + 1);

		SaveText_NewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "}");

		++ContainerIt;
	}

	return true;
}
