// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_HASH
#define FRAMEWORK_HASH

#include "base.h"

namespace NFramework
{
	// Hash functions
	uint32 GetHash(const char *pString);
	uint32 GetHash(const class CString &String);
	uint32 GetHash(const class CStaticString &String);
}

#endif
