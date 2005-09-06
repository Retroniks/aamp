// ----------------------------------------------------------------
// File: string.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_STRING_
#define _FRAMEWORK_STRING_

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
		CString(const CString &_String);
		CString(const int8 *_pString);
		~CString();

		void			operator = (const CString &_String);
		bool			operator == (const CString &_String) 								const;
		bool			operator != (const CString &_String) 								const;
		CString			operator + (int8 _Char)												const;
		CString			operator + (const CString &_String)									const;
		friend CString	operator + (const int8 *_pString1, const CString &_String2)					{ return CString(_pString1) + _String2; }
		void 			operator += (int8 _Char);
		void 			operator += (const CString &_String);
		int8&			operator [] (int _Index);
		int8			operator [] (int _Index)											const;

		int8&			First()																		{ return m_Vector.First(); }
		int8&			Last()																		{ return m_Vector.Last(); }
		const int8&		First()																const	{ return m_Vector.First(); }
		const int8&		Last()																const	{ return m_Vector.Last(); }
		const int8*		LinearAddress()														const	{ return m_Vector.LinearAddress(); }
		int8*			LinearAddress()																{ return m_Vector.LinearAddress(); }
		const int8*		CStr()																const;
		
		const CString&	Format(const int8 *_pFormat,...);
		int				ToInt()																const;
		fp32			ToFloat()															const;
		bool			ToBool()															const;
		CString			ToLower()															const;
		CString			ToUpper()															const;

		void 			Clear();
		void 			SetLength(int _Size);
		void 			EraseByIndex(int _Index);
		void 			EraseLast();
		void			Trim();
		bool 			BeginsWith(const CString &_String) 									const;
		bool			Empty()																const;
		int				Length()															const;

		bool			HasFileExt()														const;
		void			RemoveFileExt();
		void			RemoveFilePath();

		int				Find(int8 _Char)													const;
		int				Find(const CString &_String)										const;
		int				FindFromEnd(int8 _Char)												const;
		bool			Replace(const CString &_Replace, const CString &_With);
		void			RemoveAll(int8 _Char);

		void			Explode(TVector<CString> &_SubStrings, int8 _Seperator = ' ')		const;
		CString			SubString(int _Pos, int _Len)										const;
		CString 		GetFirstSubString(int8 _Seperator)									const;
		CString 		GetLastSubString(int8 _Seperator)									const;
		CString 		BitStringToByteString()												const;
		CString 		ByteStringToBitString(int32 _Bits)									const;

	private:
		TVector<int8>	m_Vector;

		mutable bool	m_Changed;
		mutable int8*	m_pCString;
	};

}

#endif
