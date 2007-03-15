// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_HASH
#define FRAMEWORK_HASH

#include <foo/base/base.h>

namespace NFramework
{
	// Hash functions
	uint32 GetHash(const char *pString);
	uint32 GetHash(const class CString &String);
}

#endif
