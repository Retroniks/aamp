// ----------------------------------------------------------------
// File: propertyutil.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/file.h>
#include <framework/base/stream/stream.h>
#include <framework/base/stream/streamutil.h>
#include <framework/base/stream/filesystem.h>
#include <framework/base/container/path.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/container/propertytree.h>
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

	// Read INI configuration files
	static bool ReadINI(const FString& Filename, FPropertyTreeStringKey&);
	// Write INI configuration files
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
	// Helper functions for read/write to text files
	template <typename T> static bool WriteText(FOutputStream&, const FPropertyTree<T>&, int Indentation);
	template <typename T> static bool DoJoin(const FArray<FPropertyTree<T>*>& Stack, const FString& Key);
	template <typename T> static bool DoJoinFile(FPropertyTree<T>&, const FString& Filename, LLoadContext* pContext);

	// Helper functions for read/write to binary files
	static void ReadBinaryProperty(FInputStream&, FProperty&);
	static void WriteBinaryProperty(FOutputStream&, const FProperty&);

	// Generic helper functions
	static void WriteNewLine(FOutputStream&, int Indentation = 0);
	static void ReportError(FInputStream&, const FString&, int LineNumber);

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
	if (Properties.IsProperty(Key))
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
	if (Properties.IsProperty(Key))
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
		if (Stack[i]->IsContainer(Key))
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
		FPropertyTree<T> ParentProperties;
		if (ReadText(JoinFilename, ParentProperties, pContext))
			rProperties.Join(ParentProperties);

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

	LToken Token = T_UNASSIGNED;
	LToken LastToken = T_UNASSIGNED;
	LScanner Scanner;
	FString ValueData;
	FString LastIdentifier;
	FProperty::LType LastType = FProperty::T_UNASSIGNED;
	FArray<FProperty> PendingPropertyArray;
	FArray<FPropertyTree<T>*> Stack;

	int ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN;
	bool bPropertyArrayDeclaration = false;

	rProperties.Clear();
	Stack.PushBack(&rProperties);

	while (Scanner.ParseNext(File))
	{
		Token = Scanner.IdentifyToken(false);

		if (!(ExpectedTokens & Token))
		{
			const FString Error = FStringFormat("unexpected token '%s': expected 0x%X, got 0x%X", Scanner.GetOutput().GetPtr(), ExpectedTokens, Token);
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

					if (!DoJoin(Stack, IdentifierString))
					{
						const FString Error = FStringFormat("inherit: '%s' file not found", IdentifierString.GetPtr());
						ReportError(File, Error, Scanner.GetLineNumber());
					}
				
					ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;
				}
				else if (LastToken == T_DATATYPE)
					ExpectedTokens = T_VALUE | T_ARRAY_BEGIN;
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
					const FString Error = FStringFormat("unknown type '%s' used", Scanner.GetOutput().GetPtr());
					ReportError(File, Error, Scanner.GetLineNumber());
					return false;
				}
				break;
			}

			case T_VALUE:
			{
				ValueData = Scanner.GetOutput();
				ValueData.RemoveAll('"');

				if (bPropertyArrayDeclaration)
					ExpectedTokens = T_VALUE | T_ARRAY_END;
				else
					ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

				if (bPropertyArrayDeclaration)
				{
					// We are currently building a property array so just append this property
					FProperty Property;
					Property.SetValue(LastType, ValueData);
					PendingPropertyArray.PushBack(Property);
				}
				if (LastToken == T_IDENTIFIER)
				{
					// Last token was an identifier which was the key declaration for this single property
					FProperty& rProperty = Stack.GetLast()->GetProperty(LastIdentifier);

					if (!rProperty.SetValue(LastType, ValueData))
					{
						const FString Error = FStringFormat("property value '%s' is erroneous", ValueData.GetPtr());
						ReportError(File, Error, Scanner.GetLineNumber());
					}
				}
				else if (LastToken == T_JOIN)
				{
					if (!DoJoinFile(*Stack.GetLast(), ValueData, pContext))
					{
						const FString Error = FStringFormat("inherit: file '%s' not found", ValueData.GetPtr());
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
				Stack.GetLast()->SetContainer(Key, pSubContainer);
				Stack.PushBack(pSubContainer);

				break;
			}

			case T_CURLYBRACKET_END:
			{
				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

				if (Stack.GetLength() <= 1)
				{
					ReportError(File, "too many '}'?", Scanner.GetLineNumber());
					return false;
				}

				Stack.PopBack();
				break;
			}

			case T_ARRAY_BEGIN:
			{
				// Start property array declaration
				F_ASSERT(!bPropertyArrayDeclaration);
				bPropertyArrayDeclaration = true;
				ExpectedTokens = T_VALUE | T_ARRAY_END;
				break;
			}

			case T_ARRAY_END:
			{
				// Finish property array declaration
				F_ASSERT(bPropertyArrayDeclaration);
				bPropertyArrayDeclaration = false;
				ExpectedTokens = T_STRUCT | T_DATATYPE | T_JOIN | T_CURLYBRACKET_END;

				// Make a copy of all properties in the array
				const int nProperties = PendingPropertyArray.GetLength();
				FProperty* pProperties = new FProperty [nProperties];
				for (int i = 0; i < nProperties; i++)
					pProperties[i] = PendingPropertyArray[i];

				// Set array
				Stack.GetLast()->SetPropertyArray(LastIdentifier, pProperties, nProperties);

				// Clear for next declaration
				PendingPropertyArray.Clear();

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

	if (Stack.GetLength() > 1)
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
	FBlockFileWriter File(Filename);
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

	FString ValueStr;
	bool bExtraNewline = false;

	// Write properties
	for (auto It = Container.GetIterator(); It; ++It)
	{
		if (It->IsProperty())
		{
			const FProperty& Property = It->GetProperty();
			const char* pTypeStr = Property.GetTypeAsString();
			F_VERIFY(Property.GetValueAsString(ValueStr));

			WriteNewLine(rStream, Indentation);
			FStreamUtil::WriteString(rStream, pTypeStr);
			FStreamUtil::WriteString(rStream, " ");
			FStreamUtil::WriteString(rStream, It.GetKey());
			FStreamUtil::WriteString(rStream, " \"");
			FStreamUtil::WriteString(rStream, ValueStr);
			FStreamUtil::WriteString(rStream, "\"");

			bExtraNewline = true;
		}
		else if (It->IsPropertyArray())
		{
			const FProperty* pProperties = It->GetPropertyArray();
			const int nProperties = It->GetArrayLength();
			const char* pTypeStr = pProperties[0].GetTypeAsString();

			WriteNewLine(rStream, Indentation);
			FStreamUtil::WriteString(rStream, pTypeStr);
			FStreamUtil::WriteString(rStream, " ");
			FStreamUtil::WriteString(rStream, It.GetKey());
			FStreamUtil::WriteString(rStream, " [");

			for (int i = 0; i < nProperties; i++)
			{
				F_VERIFY(pProperties[i].GetValueAsString(ValueStr));
				WriteNewLine(rStream, Indentation + 1);
				FStreamUtil::WriteString(rStream, "\"");
				FStreamUtil::WriteString(rStream, ValueStr);
				FStreamUtil::WriteString(rStream, "\"");
			}

			WriteNewLine(rStream, Indentation);
			FStreamUtil::WriteString(rStream, "]");
		}
	}

	// Write containers
	if (bExtraNewline && Container.GetNumContainers() > 0)
		FStreamUtil::WriteNewLine(rStream);

	for (auto It = Container.GetIterator(); It; ++It)
	{
		if (It->IsContainer())
		{
			WriteNewLine(rStream, Indentation);
			FStreamUtil::WriteString(rStream, "struct " + It.GetKey());
			WriteNewLine(rStream, Indentation);
			FStreamUtil::WriteString(rStream, "{");

			WriteText(rStream, It->GetContainer(), Indentation + 1);

			WriteNewLine(rStream, Indentation);
			FStreamUtil::WriteString(rStream, "}");
		}
	}

	return true;
}
