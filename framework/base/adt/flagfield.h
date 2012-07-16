// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: flagfield.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/io/stream.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFlagField
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FFlagField
{
public:
	// Construct with optional default value
	FFlagField(T DefaultFlags = (T)0) : m_Flags(DefaultFlags) { }

	// Set the specified flag on
	void Add(T Flags) { m_Flags |= Flags; }
	// Set the specified flag off
	void Remove(T Flags) { m_Flags &= ~Flags; }
	// Toggle 
	void Toggle(T Flags) { m_Flags ^= Flags; }
	// Returns true if any of the the specified flags are set
	bool IsSet(T Flags) const { return (m_Flags & Flags) != 0; }
	// Returns true if all of the the specified flags are set
	bool IsAllSet(T Flags) const { return (m_Flags & Flags) == Flags; }

	// Used for compatibility with ParseFlags mostly
	T& GetValueRef() { return m_Flags; }

	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FFlagField& v) { return s << m_Flags; }
	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FFlagField& v) { return s >> m_Flags; }

private:
	T m_Flags;
};

// 16-bit typedef
typedef FFlagField<uint16> FFlagField16;
// 32-bit typedef
typedef FFlagField<uint32> FFlagField32;
// 64-bit typedef
typedef FFlagField<uint64> FFlagField64;
