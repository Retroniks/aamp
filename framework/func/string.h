// ----------------------------------------------------------------
// File: string.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STRING
#define FRAMEWORK_STRING

#include <framework/func/vector.h>

namespace NFramework
{

	//
	// String
	//
	class CString
	{
	public:
		CString();
		CString(const CString &String);
		CString(const int8 *pString);
		~CString();

		void			operator = (const CString &);
		bool			operator == (const CString &) 										const;
		bool			operator != (const CString &) 										const;
		CString			operator + (int8)													const;
		CString			operator + (const CString &)										const;
		friend CString	operator + (const int8 *pString1, const CString &String2)					{ return CString(pString1) + String2; }
		void 			operator += (int8);
		void 			operator += (const CString &);
		int8&			operator [] (int);
		int8			operator [] (int)													const;

		int				GetLength()															const	{ return m_Vector.GetLength()-1; }
		int8&			GetFirst()																	{ return m_Vector.GetFirst(); }
		int8&			GetLast()																	{ return m_Vector[GetLength()-1]; }
		const int8&		GetFirst()															const	{ return m_Vector.GetFirst(); }
		const int8&		GetLast()															const	{ return m_Vector[GetLength()-1]; }
		const int8*		GetPointer()														const	{ return m_Vector.GetPointer(); }
		int8*			GetPointer()																{ return m_Vector.GetPointer(); }

		const CString&	Format(const int8 *pFormat, ...);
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
		bool 			BeginsWith(const CString &String) 									const;
		bool			IsEmpty()															const;

		bool			HasFileExt()														const;
		CString			GetFileExt()														const;
		CString			GetFilePath()														const;
		void			RemoveFileExt();
		void			RemoveFilePath();

		int				Find(int8 Char)														const;
		int				Find(const CString &String)											const;
		int				FindFromEnd(int8 Char)												const;
		bool			Replace(const CString &Replace, const CString &With);
		void			RemoveAll(int8 Char);

		void			Explode(TVector<CString> &SubStrings, int8 Seperator = ' ')			const;
		CString			GetSubString(int Pos, int Len)										const;
		CString 		GetFirstSubString(int8 Seperator)									const;
		CString 		GetLastSubString(int8 Seperator)									const;
		uint32	 		BitStringToNumber()													const;
		CString 		BitStringToByteString()												const;
		CString 		ByteStringToBitString(int32 Bits)									const;

	protected:
		TVector<int8>	m_Vector;
	};

}

#endif
