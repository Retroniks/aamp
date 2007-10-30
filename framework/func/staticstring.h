// ----------------------------------------------------------------
// File: staticstring.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_STATICSTRING
#define FRAMEWORK_STATICSTRING

#include <framework/base/base.h>

namespace NFramework
{
	//
	// Static String
	//
	class CStaticString
	{
	public:
		CStaticString();
		CStaticString(const int8 *pString);
		CStaticString(const CStaticString &String);

		void		operator = (const int8 *pString);
		void		operator = (const CStaticString &String);
		bool		operator == (const CStaticString &) const;
		bool		operator != (const CStaticString &) const;
		int8		operator [] (int) const;
					operator bool () { return m_pString != 0x0; }

		int			GetLength() const;
		const int8*	GetPointer() const { return m_pString; }
		int			GetInt() const;
		fp32		GetFloat() const;
		bool		GetBool() const;

	private:
		const int8*	m_pString;
	};
}

#endif
