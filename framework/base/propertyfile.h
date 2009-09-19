// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: propertyfile.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CPropertyUtil
	// Description:	A property file is a property container in a file format
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CPropertyUtil
	{
		enum EToken
		{
			T_IDENTIFIER		= 0x0001,
			T_PROPERTY_TYPE		= 0x0002,
			T_PROPERTY_VALUE	= 0x0004,
			T_BRACKET_BEGIN		= 0x0008,
			T_BRACKET_END		= 0x0010,
			T_ASSIGN_OPERATOR	= 0x0020,
			T_CONTAINER			= 0x0040,
			T_JOIN				= 0x0080,
			T_JOIN_FILE			= 0x0100,
			T_EOF				= 0x0200,
			T_UNASSIGNED		= 0x0400
		};

	public:
		CPropertyUtil();
		~CPropertyUtil();

		// Reads a text property file
		template <typename T> bool LoadText(CInputStream &, TPropertyContainer<T> &);
		// Writes a text property file
		template <typename T> bool SaveText(COutputStream &, const TPropertyContainer<T> &, int Indentation = 0);

		static void LoadBinary(CInputStream &, CPropertyContainer &);
		static void SaveBinary(COutputStream &, const CPropertyContainer &);

		static void ConvertStringToHashKey(const CStringPropertyContainer &In, CPropertyContainer &rOut);
		static void ConvertHashToStringKey(const CPropertyContainer &In, CStringPropertyContainer &rOut);

	private:
		void ClearErrorLog();
		void ReportError(const CString &, int Line);
		void WriteNewLine(COutputStream &, int Indentation = 0);

		EToken Text_ParseNext(CInputStream &, CString &rString, int &rLineNumber);

		static void Binary_ReadVariant(CInputStream &, CVariant *);
		static void Binary_WriteVariant(COutputStream &, const CVariant *);

	private:
		CInputStream* m_pStream;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	LoadText
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	bool CPropertyUtil::LoadText(CInputStream &rStream, TPropertyContainer<T> &rContainer)
	{
		m_pStream = 0x0;

		if (!rStream.IsReady())
			return false;

		m_pStream = &rStream;

		CString TokenString;
		CString LastIdentifier;
		CVariant::EType LastType;
		TArray<CString> JoinList;
		TArray<TPropertyContainer<T>*> ContainerStack;

		EToken Token = T_UNASSIGNED;
		EToken LastToken = T_UNASSIGNED;
		int ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE;

		int LineNumber = 0;
		int GeneratedKey = 0;

		rContainer.Clear();
		ContainerStack.PushBack(&rContainer);

		while ((Token = Text_ParseNext(rStream, TokenString, LineNumber)) != T_EOF)
		{
			if (!(ExpectedTokens & Token))
			{
				CString Error;
				Error.Format("unexpected token '%s': expected 0x%X, got 0x%X", TokenString.GetPtr(), ExpectedTokens, Token);
				ReportError(Error, LineNumber);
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
						Error.Format("unknown type '%s' used", TokenString.GetPtr());
						ReportError(Error, LineNumber);
						return false;
					}
					break;
				}

				case T_PROPERTY_VALUE:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_BRACKET_END;

					if (LastToken == T_ASSIGN_OPERATOR)
					{
						CVariant *pVariant = new CVariant;
						ContainerStack.GetLast()->SetVariant(LastIdentifier, pVariant);

						if (!pVariant->SetValue(LastType, TokenString))
						{
							CString Error;
							Error.Format("property value '%s' is not nice", TokenString.GetPtr());
							ReportError(Error, LineNumber);
						}
					}
					else if (LastToken == T_JOIN_FILE)
					{
						F_ASSERT2(0, "join_file not yet implemented");
					}
					else if (LastToken == T_JOIN)
					{
						JoinList.PushBack(TokenString);
					}
					break;
				}

				case T_BRACKET_BEGIN:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_BRACKET_END;

					if (LastToken == T_CONTAINER)
					{
						// If a key wasn't specified generate a key that is guaranteed to be sorted
						LastIdentifier.Format("%.8i", GeneratedKey++);
					}

					TPropertyContainer<T> *pSubContainer = new TPropertyContainer<T>;
					ContainerStack.GetLast()->SetContainer(LastIdentifier, pSubContainer);
					ContainerStack.PushBack(pSubContainer);

					break;
				}

				case T_BRACKET_END:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_BRACKET_END;

					if (ContainerStack.GetSize() <= 1)
					{
						CString Error;
						Error.Format("too many '}'?", TokenString.GetPtr());
						ReportError(Error, LineNumber);
						return false;
					}

					for (int i = 0; i < JoinList.GetSize(); i++)
					{
						if (rContainer.IsContainerKeyUsed(JoinList[i]))
						{
							const TPropertyContainer<T> &BaseContainer = rContainer.GetContainer(JoinList[i]);
							rContainer.Join(BaseContainer);
						}
						else
							ReportError("join: Container not found", LineNumber);
					}

					JoinList.Clear();
					ContainerStack.PopBack();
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
					F_BREAKPOINT();
			}

			LastToken = Token;
		}

		if (ContainerStack.GetSize() > 1)
		{
			ReportError("unexpected end of file. missing '}'?", LineNumber);
			return false;
		}

		return true;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	SaveText
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	bool NFramework::CPropertyUtil::SaveText(COutputStream &rStream, const TPropertyContainer<T> &Container, int Indentation)
	{
		using namespace NStreamUtil;

		m_pStream = 0x0;

		if (!rStream.IsReady())
			return false;

		bool bExtraNewline = false;

		// Write variants
		typename TPropertyContainer<T>::CConstVariantIterator VariantIt = Container.GetVariantIterator();

		while (VariantIt.IsValid())
		{
			CString ValueStr;
			const CVariant* pVariant = *VariantIt;
			const char *pTypeStr = pVariant->GetTypeAsString();
			bool bValueOk = pVariant->GetValueAsString(ValueStr);

			F_ASSERT(bValueOk);

			WriteNewLine(rStream, Indentation);
			WriteString(rStream, pTypeStr);
			WriteString(rStream, " ");
			WriteString(rStream, VariantIt.GetKey());
			WriteString(rStream, " = \"");
			WriteString(rStream, ValueStr);
			WriteString(rStream, "\""); 

			++VariantIt;

			bExtraNewline = true;
		}

		// Write containers
		typename TPropertyContainer<T>::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

		if (bExtraNewline && Container.GetNumContainers() > 0)
			WriteNewLine(rStream);

		while (ContainerIt.IsValid())
		{
			WriteNewLine(rStream, Indentation);
			WriteString(rStream, "container " + ContainerIt.GetKey());
			WriteNewLine(rStream, Indentation);
			WriteString(rStream, "{");

			SaveText(rStream, **ContainerIt, Indentation + 1);

			WriteNewLine(rStream, Indentation);
			WriteString(rStream, "}");

			++ContainerIt;
		}

		return true;
	}
}

#endif
