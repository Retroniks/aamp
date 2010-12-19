// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "base.h"

// Hash functions
uint32 FHash32(const char* pString);
uint32 FHash32(const class FString&);
uint32 FHash32(const class FStaticString&);

uint64 FHash64(const char* pString);
uint64 FHash64(const class FString&);
uint64 FHash64(const class FStaticString&);
