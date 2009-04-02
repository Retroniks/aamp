// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: string.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STRING
#define FRAMEWORK_STRING

#include "array.h"
#include "podarray.h"

namespace NFramework
{
	class CStaticString;

	// TODO: Need cleanup

	// String class
	class CString
	{
	public:
		CString();
		CString(const char *pString);
		CString(const CString &String);
		CString(const CStaticString &String);
		~CString();

		void			operator = (const CString &);
		bool			operator == (const char *) 											const;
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

		int				GetLength()															const	{ return m_Array.GetSize()-1; }
		char&			GetFirst()																	{ return m_Array.GetFirst(); }
		char&			GetLast()																	{ return m_Array[GetLength()-1]; }
		const char&		GetFirst()															const	{ return m_Array.GetFirst(); }
		const char&		GetLast()															const	{ return m_Array[GetLength()-1]; }
		const char*		GetPointer()														const	{ return m_Array.GetPointer(); }
		char*			GetPointer()																{ return m_Array.GetPointer(); }
		int				GetInt()															const;
		fp32			GetFloat()															const;
		bool			GetBool()															const;
		CString			GetLowerCase()														const;
		CString			GetUpperCase()														const;

		void			InsertAt(int Index, int Char);
		void 			RemoveAt(int Index);
		void 			PopBack();

		void			Trim();
		void 			Clear();
		void 			SetLength(int Size);
		const CString&	Format(const char *pFormat, ...);
		bool 			BeginsWith(const CString &String) 									const;
		bool			IsEmpty()															const;
		bool			IsNotEmpty()														const;
		bool			IsValidIndex(int Index)												const;

		int				Find(char Char, int Start = 0)										const;
		int				Find(const CString &String, int Start = 0)							const;
		int				FindReverse(char Char, int Start = -1)								const;
		bool			Replace(const CString &Replace, const CString &With);
		void			RemoveAll(char Char);

		void			Split(TArray<CString> &SubStrings, char Seperator = ' ')			const;
		CString			GetSubString(int iStart, int iEnd = -1)								const;
		CString 		GetFirstSubString(char Seperator)									const;
		CString 		GetLastSubString(char Seperator)									const;

	protected:
		TPodArray<char>	m_Array;
	};
}

#endif
