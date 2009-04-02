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
	int32 GetHash(const char *pString);
	int32 GetHash(const class CString &String);
	int32 GetHash(const class CStaticString &String);
}

#endif
