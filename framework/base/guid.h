// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guid.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GUID_H
#define FRAMEWORK_GUID_H

#include "stream.h"
#include "string.h"

// Returns a unique global 64-bit identifier
uint64 FGenerateGUID();
// Converts a 64-bit GUID to a string
FString FGetStringFromGUID(uint64 GUID);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGuid
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGuid
{
public:
	FGuid() { Generate(); }
	FGuid(uint64 Guid) : m_Guid64(Guid) { }

	void Generate();

	uint64 GetUInt64() const { return m_Guid64; }
	FString GetString() const; 

	friend FInputStream& operator >> (FInputStream& s, FGuid& o)			{ return s >> o.m_Guid64; }
	friend FOutputStream& operator << (FOutputStream& s, const FGuid& o)	{ return s << o.m_Guid64; }

private:
	uint64 m_Guid64;
};
  
#endif
