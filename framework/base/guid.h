// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guid.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/io/stream.h>
#include "string.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGuid64
// Description: 64-bit global unique identifier
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGuid64
{
public:
	FGuid64() { Generate(); }
	FGuid64(uint64 Guid) : m_Guid64(Guid) { }
	FGuid64(const FGuid64& Guid) : m_Guid64(Guid.m_Guid64) { }

	void Generate();

	uint64 GetUInt64() const { return m_Guid64; }
	FString GetString() const; 

	friend FInputStream& operator >> (FInputStream& s, FGuid64& o)			{ return s >> o.m_Guid64; }
	friend FOutputStream& operator << (FOutputStream& s, const FGuid64& o)	{ return s << o.m_Guid64; }

private:
	uint64 m_Guid64;
};
