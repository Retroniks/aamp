// ----------------------------------------------------------------
// File: propertyfile.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_PROPERTYFILE
#define FRAMEWORK_PROPERTYFILE

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/string.h>
#include <framework/base/streamutil.h>
#include <framework/base/propertycontainer.h>

namespace NFramework
{
	class CInputStream;

	// A property file is a property container in a file format
	class CPropertyFile
	{
		enum EToken
		{
			T_IDENTIFIER		= 0x01,
			T_PROPERTY_TYPE		= 0x02,
			T_PROPERTY_VALUE	= 0x04,
			T_BRACKET_BEGIN		= 0x08,
			T_BRACKET_END		= 0x10,
			T_ASSIGN_OPERATOR	= 0x20,
			T_CONTAINER			= 0x40,
			T_EOF				= 0x80,
			T_UNASSIGNED		= 0x100
		};

	public:
		CPropertyFile();
		~CPropertyFile();

		template <typename T> bool ReadText(CInputStream &, TPropertyContainer<T> &);			// Reads a binary property file
		template <typename T> bool ReadBinary(CInputStream &, TPropertyContainer<T> &);			// Reads a text property file

		template <typename T> bool WriteText(COutputStream &, const TPropertyContainer<T> &);	// Writes a binary property file
		template <typename T> bool WriteBinary(COutputStream &, const TPropertyContainer<T> &);	// Writes a readable text property file

		void PrintErrorLog();

	private:
		void ClearErrorLog();
		void ReportError(CInputStream &, const CString &);
		void WriteNewLine(COutputStream &);

		EToken GetToken(CInputStream &, CString &rString);

	private:
		int m_CurrentLine;
		int m_CurrentIndentation;
		int m_GeneratedKey;
	};

	// ----------------------------------------------------------------
	// Name:		ReadText
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool CPropertyFile::ReadText(CInputStream &rStream, TPropertyContainer<T> &Container)
	{
		if (!rStream.IsReady())
			return false;

		CString TokenString;
		CString LastIdentifier;
		CVariant::EType LastType;
		TArray<TPropertyContainer<T>*> ContainerStack;

		EToken Token = T_UNASSIGNED;
		EToken LastToken = T_UNASSIGNED;
		int ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE;

		m_CurrentLine = 0;

		Container.Clear();
		ContainerStack.PushBack(&Container);

		while ((Token = GetToken(rStream, TokenString)) != T_EOF)
		{
			if (!(ExpectedTokens & Token))
			{
				CString Error;
				Error.Format("unexpected token '%s': expected 0x%X, got 0x%X", TokenString.GetPointer(), ExpectedTokens, Token);
				ReportError(rStream, Error);
				return false;
			}

			switch (Token)
			{
				case T_CONTAINER:
				{
					ExpectedTokens = T_IDENTIFIER | T_BRACKET_BEGIN;
					LastIdentifier = TokenString;
					break;
				}

				case T_IDENTIFIER:
				{
					ExpectedTokens = T_ASSIGN_OPERATOR | T_BRACKET_BEGIN;
					LastIdentifier = TokenString;
					break;
				}

				case T_PROPERTY_TYPE:
				{
					ExpectedTokens = T_IDENTIFIER;
					LastType = CVariant::GetTypeFromString(TokenString);
					if (LastType == CVariant::T_UNASSIGNED)
					{
						CString Error;
						Error.Format("unknown type '%s' used", TokenString.GetPointer());
						ReportError(rStream, Error);
						return false;
					}
					break;
				}

				case T_PROPERTY_VALUE:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_BRACKET_END;

					CVariant *pVariant = new CVariant;
					ContainerStack.GetLast()->SetVariant(LastIdentifier, pVariant);

					if (!pVariant->SetValue(LastType, TokenString))
					{
						CString Error;
						Error.Format("property value '%s' is not nice", TokenString.GetPointer());
						ReportError(rStream, Error);
					}

					break;
				}

				case T_BRACKET_BEGIN:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_BRACKET_END;

					if (LastToken == T_CONTAINER)
					{
						// If a key wasn't specified generate a key that is guaranteed to be sorted
						LastIdentifier.Format("%.8i", m_GeneratedKey++);
					}

					TPropertyContainer<T> *pSubContainer = new TPropertyContainer<T>;
					ContainerStack.GetLast()->SetContainer(LastIdentifier, pSubContainer);
					ContainerStack.PushBack(pSubContainer);

					break;
				}

				case T_BRACKET_END:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_BRACKET_END;

					if (ContainerStack.GetSize() <= 1)
					{
						CString Error;
						Error.Format("too many '}'?", TokenString.GetPointer());
						ReportError(rStream, Error);
						return false;
					}

					ContainerStack.PopBack();
					break;
				}

				case T_ASSIGN_OPERATOR:
				{
					ExpectedTokens = T_PROPERTY_VALUE;
					break;
				}

				default:
					FW_BREAKPOINT();
			}

			LastToken = Token;
		}

		if (ContainerStack.GetSize() > 1)
		{
			ReportError(rStream, "unexpected end of file. missing '}'?");
			return false;
		}

		return true;
	}

	// ----------------------------------------------------------------
	// Name:		Write
	// Description: None
	// ----------------------------------------------------------------
	template <typename T>
	bool NFramework::CPropertyFile::WriteText(COutputStream &rStream, const TPropertyContainer<T> &Container)
	{
		using namespace NStreamUtil;

		if (!rStream.IsReady())
			return false;

		bool ExtraNewline = false;

		// Write variants
		typename TPropertyContainer<T>::CConstVariantIterator VariantIt = Container.GetVariantIterator();

		while (VariantIt.IsValid())
		{
			const CVariant* pVariant = *VariantIt;

			WriteNewLine(rStream);
			WriteString(rStream, pVariant->GetTypeAsString());
			WriteString(rStream, " ");
			WriteString(rStream, VariantIt.GetKey());
			WriteString(rStream, " = \"");
			WriteString(rStream, pVariant->GetValueAsString());
			WriteString(rStream, "\""); 

			++VariantIt;

			ExtraNewline = true;
		}

		// Write containers
		typename TPropertyContainer<T>::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

		if (ExtraNewline && Container.GetNumContainers() > 0)
			WriteNewLine(rStream);

		while (ContainerIt.IsValid())
		{
			WriteNewLine(rStream);
			WriteString(rStream, "container " + ContainerIt.GetKey());
			WriteNewLine(rStream);
			WriteString(rStream, "{");

			m_CurrentIndentation++;

			WriteText(rStream, **ContainerIt);

			m_CurrentIndentation--;

			WriteNewLine(rStream);
			WriteString(rStream, "}");

			++ContainerIt;
		}

		return true;
	}
}

#endif
