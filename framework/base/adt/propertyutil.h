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
		T_CURLYBRACKET_BEGIN	= F_BIT(0),
		T_CURLYBRACKET_END		= F_BIT(1),
		T_ARRAY_BEGIN			= F_BIT(2),
		T_ARRAY_END				= F_BIT(3),
		T_ASSIGN_OPERATOR		= F_BIT(4),
		T_IDENTIFIER			= F_BIT(5),
		T_DATATYPE				= F_BIT(6),
		T_VALUE					= F_BIT(7),
		T_STRUCT				= F_BIT(8),
		T_JOIN					= F_BIT(9),
		T_UNASSIGNED			= F_BIT(10)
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
		LToken IdentifyToken(bool bINIFile) const;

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

	// Convert string keys to hash keys
	static void ConvertStringToHashKey(const FPropertyTreeStringKey& In, FPropertyTreeHashKey& rOut);
	// Convert hash keys to string keys
	static void ConvertHashToStringKey(const FPropertyTreeHashKey& In, FPropertyTreeStringKey& rOut);

	// Read INI text file
	static bool ReadINI(const FString& Filename, FPropertyTreeStringKey&);
	// Write INI text file
	static bool WriteINI(const FString& Filename, const FPropertyTreeStringKey&);

	// Read binary property tree
	static bool ReadBinary(FInputStream&, FPropertyTreeHashKey&);
	// Write binary property tree
	static bool WriteBinary(FOutputStream&, const FPropertyTreeHashKey&);

	// Read text property tree
	template <typename T> static bool ReadText(const FString& Filename, FPropertyTree<T>&, LLoadContext* pContext = nullptr);
	// Write text property tree
	template <typename T> static bool WriteText(const FString& Filename, const FPropertyTree<T>&, int Indentation = 0);

	// Gets a value from the property tree if it exists, otherwise the default value is set in the property tree and returned
	template <typename T, typename T2> static T2 GetAndSetValue(FPropertyTree<T>&, const T& Key, const T2& DefaultValue);

	// Parse a rect property
	template <typename T, typename T2> static FRect<T2> ParseRect(const FPropertyTree<T>&, const T& Key, const FRect<T2>& Default);
	// Parse a margin property
	template <typename T, typename T2> static FMargin<T2> ParseMargin(const FPropertyTree<T>&, const T& Key, const FMargin<T2>& Default);

private:
	template <typename T> static bool WriteText(FOutputStream&, const FPropertyTree<T>&, int Indentation);
	template <typename T> static bool DoJoin(const FArray<FPropertyTree<T>*>& Stack, const FString& Key);
	template <typename T> static bool DoJoinFile(FPropertyTree<T>&, const FString& Filename, LLoadContext* pContext);

	static void WriteNewLine(FOutputStream&, int Indentation = 0);
	static void ReportError(FInputStream&, const FString&, int LineNumber);

	static void ReadBinaryProperty(FInputStream&, FProperty*);
	static void WriteBinaryProperty(FOutputStream&, const FProperty*);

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
		if (ReadText(JoinFilename, Super, pContext))
			rProperties.Join(Super);

				return true;
			}

	return false;
}

// ----------------------------------------------------------------
// Function:	ReadText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::ReadText(const FString& Filename, FPropertyTree<T>& rProperties, LLoadContext* pContext)
{
	FBlockFileReader File(Filename);
	if (!File.IsReady())
		return false;

	LLoadContext Context;
	if (!pContext)
		pContext = &Context;
	pContext->m_Path = FPath::FilenameConstruct(Filename).GetDirectories();

	LScanner Scanner;

	FString LastIdentifier;
	FProperty::LType LastType = FProperty::T_UNASSIGNED;
	FArray<FPropertyTree<T>*> RegStack;

	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;

	int ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN;

	rProperties.Clear();
	RegStack.PushBack(&rProperties);

	while (Scanner.ParseNext(File))
	{
		Token = Scanner.IdentifyToken(false);

		if (!(ExpectedTokens & Token))
		{
			FString Error = FStringFormat("unexpected token '%s': expected 0x%X, got 0x%X", Scanner.GetOutput().GetPtr(), ExpectedTokens, Token);
			ReportError(File, Error, Scanner.GetLineNumber());
			return false;
		}

		switch (Token)
		{
			case T_STRUCT:
			{
				ExpectedTokens = T_IDENTIFIER | T_CURLYBRACKET_BEGIN;
				LastIdentifier = Scanner.GetOutput();
				break;
			}

			case T_IDENTIFIER:
			{
				if (LastToken == T_JOIN)
				{
					const FString& IdentifierString = Scanner.GetOutput();

					if (!DoJoin(RegStack, IdentifierString))
					{
						FString Error = FStringFormat("inherit: '%s' file not found", IdentifierString.GetPtr());
						ReportError(File, Error, Scanner.GetLineNumber());
					}
				
					ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;
				}
				else if (LastToken == T_DATATYPE)
					ExpectedTokens = T_VALUE;
				else if (LastToken == T_STRUCT)
					ExpectedTokens = T_CURLYBRACKET_BEGIN;
				else
					F_ASSERT(false);

				LastIdentifier = Scanner.GetOutput();
				break;
			}

			case T_DATATYPE:
			{
				ExpectedTokens = T_IDENTIFIER;
				LastType = FProperty::GetTypeFromString(Scanner.GetOutput());
				if (LastType == FProperty::T_UNASSIGNED)
				{
					FString Error;
					Error.Format("unknown type '%s' used", Scanner.GetOutput().GetPtr());
					ReportError(File, Error, Scanner.GetLineNumber());
					return false;
				}
				break;
			}

			case T_VALUE:
			{
				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

				FString ValueData = Scanner.GetOutput();
				ValueData.RemoveAll('"');

				if (LastToken == T_IDENTIFIER)
				{
					FProperty* pProperty = new FProperty;
					RegStack.GetLast()->SetProperty(LastIdentifier, pProperty);

					if (!pProperty->SetValue(LastType, ValueData))
					{
						FString Error = FStringFormat("property value '%s' is erroneous", ValueData.GetPtr());
						ReportError(File, Error, Scanner.GetLineNumber());
					}
				}
				else if (LastToken == T_JOIN)
				{
					if (!DoJoinFile(*RegStack.GetLast(), ValueData, pContext))
					{
						FString Error = FStringFormat("inherit: file '%s' not found", ValueData.GetPtr());
						ReportError(File, Error, Scanner.GetLineNumber());
					}
				}
				break;
			}

			case T_CURLYBRACKET_BEGIN:
			{
				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

				T Key(LastIdentifier);

				if (LastToken == T_STRUCT)
				{
					// If a key wasn't specified generate a key that is guaranteed to be sorted
					Key = T::GenerateSequential(ms_SequentialKey++);
				}

				FPropertyTree<T>* pSubContainer = new FPropertyTree<T>;
				RegStack.GetLast()->SetContainer(Key, pSubContainer);
				RegStack.PushBack(pSubContainer);

				break;
			}

			case T_CURLYBRACKET_END:
			{
				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

				if (RegStack.GetLength() <= 1)
				{
					ReportError(File, "too many '}'?", Scanner.GetLineNumber());
					return false;
				}

				RegStack.PopBack();
				break;
			}

			case T_JOIN:
			{
				ExpectedTokens = T_VALUE | T_IDENTIFIER;
				break;
			}

			default:
				F_BREAKPOINT;
		}

		LastToken = Token;
	}

	if (RegStack.GetLength() > 1)
	{
		ReportError(File, "unexpected end of file. missing '}'?", Scanner.GetLineNumber());
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	WriteText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::WriteText(const FString& Filename, const FPropertyTree<T>& Container, int Indentation)
{
	FFileWriter File(Filename);
	return WriteText(File, Container, Indentation);
}

// ----------------------------------------------------------------
// Function:	WriteText
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FPropertyUtil::WriteText(FOutputStream& rStream, const FPropertyTree<T>& Container, int Indentation)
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
		F_VERIFY( pProperty->GetValueAsString(ValueStr) );

		WriteNewLine(rStream, Indentation);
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
		WriteNewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "struct " + ContainerIt.GetKey());
		WriteNewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "{");

		WriteText(rStream, **ContainerIt, Indentation + 1);

		WriteNewLine(rStream, Indentation);
		FStreamUtil::WriteString(rStream, "}");

		++ContainerIt;
	}

	return true;
}
