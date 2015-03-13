// ----------------------------------------------------------------
// File: flagfield.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/stream/stream.h>

// ----------------------------------------------------------------
// Class:		FFlagField
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FFlagField
{
public:
	// Construct with optional default value
	FFlagField(T DefaultFlags = (T)0) : m_Flags(DefaultFlags) { }
	// Construct from another flag field
	FFlagField(const FFlagField<T>& FlagField) : m_Flags(FlagField.m_Flags) { }

	// Set the specified flag on or off
	void Set(T Flags, bool bOn) { if (bOn) Add(Flags); else Remove(Flags); }
	// Set the specified flag on
	void Add(T Flags) { m_Flags = T(m_Flags | Flags); }
	// Set the specified flag off
	void Remove(T Flags) { m_Flags = T(m_Flags & ~Flags); }
	// Set all flags off
	void RemoveAll() { m_Flags = (T)0; }
	// Toggle 
	void Toggle(T Flags) { m_Flags = T(m_Flags ^ Flags); }
	// Returns true if the specified (or any of if many) flag is set
	bool IsSet(T Flags) const { return (m_Flags & Flags) != 0; }
	// Returns true if any flag is set
	bool IsAnySet() const { return m_Flags != 0; }
	// Returns true if any of the the specified flags are set
	bool IsAnySet(int Flags) const { return (m_Flags & Flags) != 0; }
	// Returns true if all of the the specified flags are set
	bool IsAllSet(T Flags) const { return (m_Flags & Flags) == Flags; }

	// Used for compatibility with ParseFlags mostly
	T GetValue() const { return m_Flags; }

	// Serialize
	friend FOutputStream& operator << (FOutputStream& s, const FFlagField& v) { return s << v.m_Flags; }
	// Deserialize
	friend FInputStream& operator >> (FInputStream& s, FFlagField& v) { return s >> v.m_Flags; }

private:
	T m_Flags;
};
