// ----------------------------------------------------------------
// File: time.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FDuration
// Description: Represents a span of time, stored internally as nanoseconds
// ----------------------------------------------------------------
class FDuration
{
public:
	// Construct zero duration
	FDuration() : m_Nanoseconds(0) { }
	// Default destructor
	~FDuration() = default;

	// Construct from nanoseconds
	static FDuration FromNanoseconds(int64 Nanoseconds) { FDuration d; d.m_Nanoseconds = Nanoseconds; return d; }
	// Construct from seconds
	static FDuration FromSeconds(float64 Seconds) { return FromNanoseconds(int64(Seconds * 1e9)); }
	// Construct from milliseconds
	static FDuration FromMilliseconds(float64 Milliseconds) { return FromNanoseconds(int64(Milliseconds * 1e6)); }
	// Construct from microseconds
	static FDuration FromMicroseconds(float64 Microseconds) { return FromNanoseconds(int64(Microseconds * 1e3)); }

	// Returns duration in seconds
	float64 ToSeconds() const { return float64(m_Nanoseconds) * 1e-9; }
	// Returns duration in milliseconds
	float64 ToMilliseconds() const { return float64(m_Nanoseconds) * 1e-6; }
	// Returns duration in microseconds
	float64 ToMicroseconds() const { return float64(m_Nanoseconds) * 1e-3; }
	// Returns duration in nanoseconds as floating point
	float64 ToNanosecondsF64() const { return float64(m_Nanoseconds); }
	// Returns duration in seconds, truncated to integer
	int64 ToSecondsInt64() const { return m_Nanoseconds / 1000000000LL; }
	// Returns duration in milliseconds, truncated to integer
	int64 ToMillisecondsInt64() const { return m_Nanoseconds / 1000000LL; }
	// Returns duration in microseconds, truncated to integer
	int64 ToMicrosecondsInt64() const { return m_Nanoseconds / 1000LL; }
	// Returns duration in nanoseconds
	int64 ToNanoseconds() const { return m_Nanoseconds; }

	// Returns true if duration is zero
	bool IsZero() const { return m_Nanoseconds == 0; }
	// Returns true if duration is greater than zero
	bool IsPositive() const { return m_Nanoseconds > 0; }
	// Returns true if duration is less than zero
	bool IsNegative() const { return m_Nanoseconds < 0; }

	// Arithmetic operators
	FDuration operator - () const { return FromNanoseconds(-m_Nanoseconds); }
	FDuration operator + (const FDuration& Other) const { return FromNanoseconds(m_Nanoseconds + Other.m_Nanoseconds); }
	FDuration operator - (const FDuration& Other) const { return FromNanoseconds(m_Nanoseconds - Other.m_Nanoseconds); }
	FDuration operator * (float64 Scalar) const { return FromNanoseconds(int64(m_Nanoseconds * Scalar)); }
	FDuration operator / (float64 Scalar) const { return FromNanoseconds(int64(m_Nanoseconds / Scalar)); }
	FDuration& operator += (const FDuration& Other) { m_Nanoseconds += Other.m_Nanoseconds; return *this; }
	FDuration& operator -= (const FDuration& Other) { m_Nanoseconds -= Other.m_Nanoseconds; return *this; }

	// Comparison operators
	bool operator == (const FDuration& Other) const { return m_Nanoseconds == Other.m_Nanoseconds; }
	bool operator != (const FDuration& Other) const { return m_Nanoseconds != Other.m_Nanoseconds; }
	bool operator <  (const FDuration& Other) const { return m_Nanoseconds <  Other.m_Nanoseconds; }
	bool operator <= (const FDuration& Other) const { return m_Nanoseconds <= Other.m_Nanoseconds; }
	bool operator >  (const FDuration& Other) const { return m_Nanoseconds >  Other.m_Nanoseconds; }
	bool operator >= (const FDuration& Other) const { return m_Nanoseconds >= Other.m_Nanoseconds; }

private:
	int64 m_Nanoseconds;
};

// ----------------------------------------------------------------
// Class:		FTime
// Description: Represents a point in time, stored internally as nanoseconds
// ----------------------------------------------------------------
class FTime
{
public:
	// Construct zero time (program-start reference point)
	FTime() : m_Nanoseconds(0) { }
	// Default destructor
	~FTime() = default;

	// Construct from seconds
	static FTime FromSeconds(float64 Seconds) { return FromNanoseconds(int64(Seconds * 1e9)); }
	// Construct from milliseconds
	static FTime FromMilliseconds(float64 Milliseconds) { return FromNanoseconds(int64(Milliseconds * 1e6)); }
	// Construct from microseconds
	static FTime FromMicroseconds(float64 Microseconds) { return FromNanoseconds(int64(Microseconds * 1e3)); }
	// Construct from nanoseconds
	static FTime FromNanoseconds(int64 Nanoseconds) { FTime t; t.m_Nanoseconds = Nanoseconds; return t; }

	// Arithmetic operators
	FDuration operator - (const FTime& Other) const { return FDuration::FromNanoseconds(m_Nanoseconds - Other.m_Nanoseconds); }
	FTime operator + (const FDuration& D) const { return FromNanoseconds(m_Nanoseconds + D.ToNanoseconds()); }
	FTime operator - (const FDuration& D) const { return FromNanoseconds(m_Nanoseconds - D.ToNanoseconds()); }
	FTime& operator += (const FDuration& D) { m_Nanoseconds += D.ToNanoseconds(); return *this; }
	FTime& operator -= (const FDuration& D) { m_Nanoseconds -= D.ToNanoseconds(); return *this; }

	// Comparison operators
	bool operator == (const FTime& Other) const { return m_Nanoseconds == Other.m_Nanoseconds; }
	bool operator != (const FTime& Other) const { return m_Nanoseconds != Other.m_Nanoseconds; }
	bool operator <  (const FTime& Other) const { return m_Nanoseconds <  Other.m_Nanoseconds; }
	bool operator <= (const FTime& Other) const { return m_Nanoseconds <= Other.m_Nanoseconds; }
	bool operator >  (const FTime& Other) const { return m_Nanoseconds >  Other.m_Nanoseconds; }
	bool operator >= (const FTime& Other) const { return m_Nanoseconds >= Other.m_Nanoseconds; }

private:
	int64 m_Nanoseconds;
};
