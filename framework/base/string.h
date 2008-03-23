// ----------------------------------------------------------------
// File: string.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STRING
#define FRAMEWORK_STRING

#include "array.h"

namespace NFramework
{
	//
	// String
	//
	class CString
	{
	public:
		CString();
		CString(const char *pString);
		CString(const CString &String);
		~CString();

		void			operator = (const CString &);
		bool			operator == (const CString &) 										const;
		bool			operator != (const CString &) 										const;
		bool			operator < (const CString &) 										const;
		CString			operator + (char)													const;
		CString			operator + (const CString &)										const;
		friend CString	operator + (const char *pString1, const CString &String2)					{ return CString(pString1) + String2; }
		void 			operator += (char);
		void 			operator += (const CString &);
		char&			operator [] (int);
		char			operator [] (int)													const;

		int				GetLength()															const	{ return m_Data.GetLength()-1; }
		char&			GetFirst()																	{ return m_Data.GetFirst(); }
		char&			GetLast()																	{ return m_Data[GetLength()-1]; }
		const char&		GetFirst()															const	{ return m_Data.GetFirst(); }
		const char&		GetLast()															const	{ return m_Data[GetLength()-1]; }
		const char*		GetPointer()														const	{ return m_Data.GetPointer(); }
		char*			GetPointer()																{ return m_Data.GetPointer(); }
		int				GetInt()															const;
		fp32			GetFloat()															const;
		bool			GetBool()															const;
		CString			GetLowerCase()														const;
		CString			GetUpperCase()														const;

		void			Trim();
		void 			Clear();
		void 			SetLength(int Size);
		void 			EraseByIndex(int Index);
		void 			EraseLast();
		const CString&	Format(const char *pFormat, ...);
		bool 			BeginsWith(const CString &String) 									const;
		bool			IsEmpty()															const;

		bool			HasFileExt()														const;
		CString			GetFileExt()														const;
		CString			GetFilePath()														const;
		void			RemoveFileExt();
		void			RemoveFilePath();

		int				Find(char Char)														const;
		int				Find(const CString &String)											const;
		int				FindFromEnd(char Char)												const;
		bool			Replace(const CString &Replace, const CString &With);
		void			RemoveAll(char Char);

		void			Explode(TArray<CString> &SubStrings, char Seperator = ' ')			const;
		CString			GetSubString(int Pos, int Len)										const;
		CString 		GetFirstSubString(char Seperator)									const;
		CString 		GetLastSubString(char Seperator)									const;
		uint32	 		BitStringToNumber()													const;
		CString 		BitStringToByteString()												const;
		CString 		ByteStringToBitString(int32 Bits)									const;

	protected:
		TArray<char>	m_Data;
	};
}

#endif
