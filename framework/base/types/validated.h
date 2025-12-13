// ----------------------------------------------------------------
// File: validated.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FValidated
// Description:	Type-safe wrapper for values with a designated invalid state
// ----------------------------------------------------------------
template <typename T, T TInvalidValue>
class FValidated
{
public:
	// Constructs an empty optional
	F_INLINE FValidated() : m_Value(TInvalidValue) {}
	// Constructs an optional with a value
	F_INLINE FValidated(const T& Value) : m_Value(Value) {}

	// Returns true if the optional contains a valid value
	F_INLINE bool IsValid() const { return m_Value != TInvalidValue; }
	// Returns true if the optional contains an invalid value
	F_INLINE bool IsInvalid() const { return m_Value == TInvalidValue; }
	// Returns the contained value (assumes IsValid() is true)
	F_INLINE const T& GetValue() const { F_ASSERT(IsValid()); return m_Value; }
	// Returns the contained value or the default if empty
	F_INLINE T GetValueOr(const T& DefaultValue) const { return IsValid() ? m_Value : DefaultValue; }
	// Dereference operator
	F_INLINE const T& operator * () const { return GetValue(); }
	// Arrow operator
	F_INLINE const T* operator -> () const { return &GetValue(); }

private:
	T m_Value;
};

using FValidatedIndex = FValidated<int, -1>;
