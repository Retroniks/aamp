// ----------------------------------------------------------------
// File: regexp.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_REGEXP_
#define _FRAMEWORK_REGEXP_

#include "string.h"
#include "nocopy.h"

typedef struct foo_regex_t regex_t;

namespace NFramework
{

	//
	// Regular Expression
	//
	class CRegExp : private CNonCopyable
	{
	public:
		CRegExp();
		CRegExp(const CString &);
		~CRegExp();

		bool Compile(const CString &);
		bool Matches(const CString &);

	private:
		regex_t *m_pRegEx;
	};
    
}

#endif
