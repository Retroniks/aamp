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

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CRegistryUtil
	// Description:	Registry I/O, utility functions
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRegistryUtil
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
		class CScanner
		{
		public:
			CScanner() : m_iChar(0), m_LineNumber(0) { }

			bool ParseNext(CInputStream &);
			bool ParseNextLine(CInputStream &);
			EToken IdentifyToken(bool bIniFile) const;

			int GetLineNumber() const { return m_LineNumber; }
			const CString& GetOutput() const { return m_Output; }
			const CString& GetOutputPrev() const { return m_OutputPrev; }

		private:
			int m_iChar;
			int m_LineNumber;

			CString m_Line;
			CString m_Output;
			CString m_OutputPrev;
		};

	public:
		CRegistryUtil();
		~CRegistryUtil();

		// .ini file
		static bool 	LoadINI(CInputStream &, CRegistryStr &);
		static bool 	SaveINI(COutputStream &, const CRegistryStr &);

		static bool		LoadBinary(CInputStream &, CRegistry &);
		static bool		SaveBinary(COutputStream &, const CRegistry &);

		static void		ConvertStringToHashKey(const CRegistryStr &In, CRegistry &rOut);
		static void		ConvertHashToStringKey(const CRegistry &In, CRegistryStr &rOut);

		template <typename T> static bool LoadText(CInputStream &, TRegistry<T> &);
		template <typename T> static bool SaveText(COutputStream &, const TRegistry<T> &, int Indentation = 0);

	private:
		static void		LoadText_ReportError(CInputStream &, const CString &, int LineNumber);
		static void		SaveText_NewLine(COutputStream &, int Indentation = 0);

		static void		LoadBinaryVariant(CInputStream &, CVariant *);
		static void		SaveBinaryVariant(COutputStream &, const CVariant *);
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	LoadText
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	bool CRegistryUtil::LoadText(CInputStream &rStream, TRegistry<T> &rReg)
	{
		if (!rStream.IsReady())
			return false;

		CScanner Scanner;

		CString LastIdentifier;
		CVariant::EType LastType;
		TArray<CString> JoinList;
		TArray<TRegistry<T>*> RegStack;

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
				CString Error;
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
					LastType = CVariant::GetTypeFromString(Scanner.GetOutput());
					if (LastType == CVariant::T_UNASSIGNED)
					{
						CString Error;
						Error.Format("unknown type '%s' used", Scanner.GetOutput().GetPtr());
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
						return false;
					}
					break;
				}

				case T_PROPERTY_VALUE:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_CURLYBRACKET_END;

					CString ValueData = Scanner.GetOutput();
					ValueData.RemoveAll('"');

					if (LastToken == T_ASSIGN_OPERATOR || LastToken == T_IDENTIFIER)
					{
						CVariant *pVariant = FNew CVariant;
						RegStack.GetLast()->SetVariant(LastIdentifier, pVariant);

						if (!pVariant->SetValue(LastType, ValueData))
						{
							CString Error;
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

					TRegistry<T> *pSubContainer = FNew TRegistry<T>;
					RegStack.GetLast()->SetContainer(LastIdentifier, pSubContainer);
					RegStack.PushBack(pSubContainer);

					break;
				}

				case T_CURLYBRACKET_END:
				{
					ExpectedTokens = T_CONTAINER | T_PROPERTY_TYPE | T_JOIN | T_JOIN_FILE | T_CURLYBRACKET_END;

					if (RegStack.GetSize() <= 1)
					{
						CString Error;
						Error.Format("too many '}'?");
						LoadText_ReportError(rStream, Error, Scanner.GetLineNumber());
						return false;
					}

					for (int i = 0; i < JoinList.GetSize(); i++)
					{
						if (rReg.IsContainerKeyUsed(JoinList[i]))
						{
							const TRegistry<T> &BaseContainer = rReg.GetContainer(JoinList[i]);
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
	bool NFramework::CRegistryUtil::SaveText(COutputStream &rStream, const TRegistry<T> &Container, int Indentation)
	{
		if (!rStream.IsReady())
			return false;

		bool bExtraNewline = false;

		// Write variants
		typename TRegistry<T>::CConstVariantIterator VariantIt = Container.GetVariantIterator();

		while (VariantIt)
		{
			CString ValueStr;
			const CVariant* pVariant = *VariantIt;
			const char *pTypeStr = pVariant->GetTypeAsString();
			bool bValueOK = pVariant->GetValueAsString(ValueStr);
			F_ASSERT(bValueOK);

			SaveText_NewLine(rStream, Indentation);
			CStreamUtil::WriteString(rStream, pTypeStr);
			CStreamUtil::WriteString(rStream, " ");
			CStreamUtil::WriteString(rStream, VariantIt.GetKey());
			CStreamUtil::WriteString(rStream, " \"");
			CStreamUtil::WriteString(rStream, ValueStr);
			CStreamUtil::WriteString(rStream, "\""); 

			++VariantIt;

			bExtraNewline = true;
		}

		// Write containers
		typename TRegistry<T>::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

		if (bExtraNewline && Container.GetNumContainers() > 0)
			CStreamUtil::WriteNewLine(rStream);

		while (ContainerIt)
		{
			SaveText_NewLine(rStream, Indentation);
			CStreamUtil::WriteString(rStream, "container " + ContainerIt.GetKey());
			SaveText_NewLine(rStream, Indentation);
			CStreamUtil::WriteString(rStream, "{");

			SaveText(rStream, **ContainerIt, Indentation + 1);

			SaveText_NewLine(rStream, Indentation);
			CStreamUtil::WriteString(rStream, "}");

			++ContainerIt;
		}

		return true;
	}
}

#endif
