// ----------------------------------------------------------------
// File: time.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FDuration
// Description:	Represents a span of time, stored internally as nanoseconds
// ----------------------------------------------------------------
class FDuration
{
public:
	// Construct zero duration
	constexpr FDuration() : m_Nanoseconds(0) { }
	// Default destructor
	~FDuration() = default;

	// Construct from nanoseconds
	static constexpr FDuration FromNanoseconds(int64 Nanoseconds) { FDuration d; d.m_Nanoseconds = Nanoseconds; return d; }
	// Construct from seconds
	static constexpr FDuration FromSeconds(float64 Seconds) { return FromNanoseconds(int64(Seconds * 1e9)); }
	// Construct from milliseconds
	static constexpr FDuration FromMilliseconds(float64 Milliseconds) { return FromNanoseconds(int64(Milliseconds * 1e6)); }
	// Construct from microseconds
	static constexpr FDuration FromMicroseconds(float64 Microseconds) { return FromNanoseconds(int64(Microseconds * 1e3)); }

	// Returns duration in seconds
	constexpr float64 ToSeconds() const { return float64(m_Nanoseconds) * 1e-9; }
	// Returns duration in milliseconds
	constexpr float64 ToMilliseconds() const { return float64(m_Nanoseconds) * 1e-6; }
	// Returns duration in microseconds
	constexpr float64 ToMicroseconds() const { return float64(m_Nanoseconds) * 1e-3; }
	// Returns duration in nanoseconds as floating point
	constexpr float64 ToNanosecondsF64() const { return float64(m_Nanoseconds); }
	// Returns duration in seconds, truncated to integer
	constexpr int64 ToSecondsInt64() const { return m_Nanoseconds / 1000000000LL; }
	// Returns duration in milliseconds, truncated to integer
	constexpr int64 ToMillisecondsInt64() const { return m_Nanoseconds / 1000000LL; }
	// Returns duration in microseconds, truncated to integer
	constexpr int64 ToMicrosecondsInt64() const { return m_Nanoseconds / 1000LL; }
	// Returns duration in nanoseconds
	constexpr int64 ToNanoseconds() const { return m_Nanoseconds; }

	// Returns the number of whole Intervals contained in this duration, truncated toward zero
	constexpr int64 CountIntervals(const FDuration& Interval) const { return m_Nanoseconds / Interval.m_Nanoseconds; }

	// Returns true if duration is zero
	constexpr bool IsZero() const { return m_Nanoseconds == 0; }
	// Returns true if duration is greater than zero
	constexpr bool IsPositive() const { return m_Nanoseconds > 0; }
	// Returns true if duration is less than zero
	constexpr bool IsNegative() const { return m_Nanoseconds < 0; }

	// Arithmetic operators
	constexpr FDuration operator - () const { return FromNanoseconds(-m_Nanoseconds); }
	constexpr FDuration operator + (const FDuration& Other) const { return FromNanoseconds(m_Nanoseconds + Other.m_Nanoseconds); }
	constexpr FDuration operator - (const FDuration& Other) const { return FromNanoseconds(m_Nanoseconds - Other.m_Nanoseconds); }
	constexpr FDuration operator % (const FDuration& Other) const { return FromNanoseconds(m_Nanoseconds % Other.m_Nanoseconds); }
	constexpr FDuration& operator += (const FDuration& Other) { m_Nanoseconds += Other.m_Nanoseconds; return *this; }
	constexpr FDuration& operator -= (const FDuration& Other) { m_Nanoseconds -= Other.m_Nanoseconds; return *this; }

	// Comparison operators
	constexpr bool operator == (const FDuration& Other) const { return m_Nanoseconds == Other.m_Nanoseconds; }
	constexpr bool operator != (const FDuration& Other) const { return m_Nanoseconds != Other.m_Nanoseconds; }
	constexpr bool operator <  (const FDuration& Other) const { return m_Nanoseconds <  Other.m_Nanoseconds; }
	constexpr bool operator <= (const FDuration& Other) const { return m_Nanoseconds <= Other.m_Nanoseconds; }
	constexpr bool operator >  (const FDuration& Other) const { return m_Nanoseconds >  Other.m_Nanoseconds; }
	constexpr bool operator >= (const FDuration& Other) const { return m_Nanoseconds >= Other.m_Nanoseconds; }

private:
	int64 m_Nanoseconds;
};

// ----------------------------------------------------------------
// Class:		FTime
// Description:	Represents a point in time, stored internally as nanoseconds
// ----------------------------------------------------------------
class FTime
{
public:
	// Construct zero time (program-start reference point)
	constexpr FTime() : m_Nanoseconds(0) { }
	// Default destructor
	~FTime() = default;

	// Construct from seconds
	static constexpr FTime FromSeconds(float64 Seconds) { return FromNanoseconds(int64(Seconds * 1e9)); }
	// Construct from milliseconds
	static constexpr FTime FromMilliseconds(float64 Milliseconds) { return FromNanoseconds(int64(Milliseconds * 1e6)); }
	// Construct from microseconds
	static constexpr FTime FromMicroseconds(float64 Microseconds) { return FromNanoseconds(int64(Microseconds * 1e3)); }
	// Construct from nanoseconds
	static constexpr FTime FromNanoseconds(int64 Nanoseconds) { FTime t; t.m_Nanoseconds = Nanoseconds; return t; }

	// Arithmetic operators
	constexpr FDuration operator - (const FTime& Other) const { return FDuration::FromNanoseconds(m_Nanoseconds - Other.m_Nanoseconds); }
	constexpr FTime operator + (const FDuration& D) const { return FromNanoseconds(m_Nanoseconds + D.ToNanoseconds()); }
	constexpr FTime operator - (const FDuration& D) const { return FromNanoseconds(m_Nanoseconds - D.ToNanoseconds()); }
	constexpr FTime& operator += (const FDuration& D) { m_Nanoseconds += D.ToNanoseconds(); return *this; }
	constexpr FTime& operator -= (const FDuration& D) { m_Nanoseconds -= D.ToNanoseconds(); return *this; }

	// Comparison operators
	constexpr bool operator == (const FTime& Other) const { return m_Nanoseconds == Other.m_Nanoseconds; }
	constexpr bool operator != (const FTime& Other) const { return m_Nanoseconds != Other.m_Nanoseconds; }
	constexpr bool operator <  (const FTime& Other) const { return m_Nanoseconds <  Other.m_Nanoseconds; }
	constexpr bool operator <= (const FTime& Other) const { return m_Nanoseconds <= Other.m_Nanoseconds; }
	constexpr bool operator >  (const FTime& Other) const { return m_Nanoseconds >  Other.m_Nanoseconds; }
	constexpr bool operator >= (const FTime& Other) const { return m_Nanoseconds >= Other.m_Nanoseconds; }

private:
	int64 m_Nanoseconds;
};
