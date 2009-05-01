// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_HASH
#define FRAMEWORK_HASH

#include "base.h"

namespace NFramework
{
	// Hash functions
	int32 Hash32(const char *pString);
	int32 Hash32(const class CString &String);
	int32 Hash32(const class CStaticString &String);
}

#endif
