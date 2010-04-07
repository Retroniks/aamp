// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_HASH
#define FRAMEWORK_HASH

#include "base.h"

// Hash functions
int32 FHash32(const char *pString);
int32 FHash32(const class FString &);
int32 FHash32(const class FStaticString &);

int64 FHash64(const char *pString);
int64 FHash64(const class FString &);
int64 FHash64(const class FStaticString &);

#endif
