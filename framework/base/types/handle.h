// ----------------------------------------------------------------
// File: handle.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FHandle
// Description: N/A
// ----------------------------------------------------------------
template <typename T, T TInvalidHandle>
class FHandle
{
public:
	using ValueType = T;

	// Construct invalid handle
	FHandle() : m_Value(TInvalidHandle) { }
	// Construct handle with value
	explicit FHandle(T Value) : m_Value(Value) { }

	// Returns true if handle is valid
	bool IsValid() const { return m_Value != TInvalidHandle; }
	// Returns true if handle is invalid
	bool IsInvalid() const { return m_Value == TInvalidHandle; }
	// Invalidate the handle
	void Invalidate() { m_Value = TInvalidHandle; }
	// Get the underlying value
	T GetValue() const { return m_Value; }

	// Compare for equality
	bool operator == (const FHandle& Other) const { return m_Value == Other.m_Value; }
	// Compare for inequality
	bool operator != (const FHandle& Other) const { return m_Value != Other.m_Value; }
	// Compare for less-than
	bool operator < (const FHandle& Other) const { return m_Value < Other.m_Value; }
	// Compare for greater-than
	bool operator > (const FHandle& Other) const { return m_Value > Other.m_Value; }

private:
	T m_Value;
};
