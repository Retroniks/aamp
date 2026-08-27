// ----------------------------------------------------------------
// File: handle.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FHandle
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, T TInvalidHandle>
class FHandle
{
public:
	using ValueType = T;

	// Construct invalid handle
	constexpr FHandle() : m_Value(TInvalidHandle) { }
	// Construct handle with value
	constexpr explicit FHandle(T Value) : m_Value(Value) { }

	// Returns true if handle is valid
	constexpr bool IsValid() const { return m_Value != TInvalidHandle; }
	// Returns true if handle is invalid
	constexpr bool IsInvalid() const { return m_Value == TInvalidHandle; }
	// Invalidate the handle
	constexpr void Invalidate() { m_Value = TInvalidHandle; }
	// Get the underlying value
	constexpr T GetValue() const { return m_Value; }

	// Compare for equality
	constexpr bool operator == (const FHandle& Other) const { return m_Value == Other.m_Value; }
	// Compare for inequality
	constexpr bool operator != (const FHandle& Other) const { return m_Value != Other.m_Value; }
	// Compare for less-than
	constexpr bool operator < (const FHandle& Other) const { return m_Value < Other.m_Value; }
	// Compare for greater-than
	constexpr bool operator > (const FHandle& Other) const { return m_Value > Other.m_Value; }

private:
	T m_Value;
};
