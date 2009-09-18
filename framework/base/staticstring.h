// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: staticstring.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STATICSTRING
#define FRAMEWORK_STATICSTRING

#include <framework/base/base.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CStaticString
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CStaticString
	{
	public:
		CStaticString();
		CStaticString(const char *pString);
		CStaticString(const CStaticString &String);

		void		operator = (const char *pString);
		void		operator = (const CStaticString &String);
		bool		operator == (const CStaticString &) const;
		bool		operator != (const CStaticString &) const;
		char		operator [] (int) const;
					operator bool ()		{ return m_pString != 0x0; }

		const char*	GetPtr()	const	{ return m_pString; }
		int			GetLength()		const;
		int			GetInt()		const;
		bool		GetBool()		const;
		fp32		GetFloat()		const;

	private:
		const char*	m_pString;
	};
}

#endif
