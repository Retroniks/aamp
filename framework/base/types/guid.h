// ----------------------------------------------------------------
// File: guid.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/stream.h>
#include <framework/base/container/string.h>

// ----------------------------------------------------------------
// Class:		FGuid64
// Description: 64-bit global unique identifier
// ----------------------------------------------------------------
class FGuid64
{
public:
	FGuid64() : m_Value64(0) { }
	// Create from string (GetStringValue)
	FGuid64(const FString&);
	// Create from uint64
	FGuid64(uint64 Guid) : m_Value64(Guid) { }
	// Create from other GUID
	FGuid64(const FGuid64& Guid) : m_Value64(Guid.m_Value64) { }

	// Generates a new unique id
	void Generate();
	// Returns value as a uint64
	uint64 GetValue() const { return m_Value64; }
	// Returns string formated value
	FString GetStringValue() const; 

	void operator = (const FGuid64& Guid) { m_Value64 = Guid.m_Value64; }
	bool operator == (const FGuid64& Guid) const { return m_Value64 == Guid.m_Value64; }

	friend FInputStream& operator >> (FInputStream& s, FGuid64& o) { return s >> o.m_Value64; }
	friend FOutputStream& operator << (FOutputStream& s, const FGuid64& o) { return s << o.m_Value64; }

private:
	uint64 m_Value64;
};
