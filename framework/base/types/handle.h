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
	FHandle() : m_Value(TInvalidHandle) { }
	FHandle(const FHandle& Other) : m_Value(Other.m_Value) { }
	explicit FHandle(T Value) : m_Value(Value) { }

	bool IsValid() const { return m_Value != TInvalidHandle; }
	bool IsInvalid() const { return m_Value == TInvalidHandle; }
	void Invalidate() { m_Value = TInvalidHandle; }

	operator const T& () const { return m_Value; }

private:
	T m_Value;
};
