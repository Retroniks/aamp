// ----------------------------------------------------------------
// File: time.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FReader;
class FWriter;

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

	// Construct from seconds
	static constexpr FDuration FromSecondsF64(float64 Seconds) { return FromNanosecondsI64(int64(Seconds * 1e9)); }
	// Construct from whole seconds
	static constexpr FDuration FromSecondsI64(int64 Seconds) { return FromNanosecondsI64(Seconds * 1000000000LL); }
	// Construct from milliseconds
	static constexpr FDuration FromMillisecondsF64(float64 Milliseconds) { return FromNanosecondsI64(int64(Milliseconds * 1e6)); }
	// Construct from whole milliseconds
	static constexpr FDuration FromMillisecondsI64(int64 Milliseconds) { return FromNanosecondsI64(Milliseconds * 1000000LL); }
	// Construct from microseconds
	static constexpr FDuration FromMicrosecondsF64(float64 Microseconds) { return FromNanosecondsI64(int64(Microseconds * 1e3)); }
	// Construct from whole microseconds
	static constexpr FDuration FromMicrosecondsI64(int64 Microseconds) { return FromNanosecondsI64(Microseconds * 1000LL); }
	// Construct from nanoseconds
	static constexpr FDuration FromNanosecondsI64(int64 Nanoseconds) { FDuration d; d.m_Nanoseconds = Nanoseconds; return d; }

	// Returns duration in seconds
	constexpr float64 ToSecondsF64() const { return float64(m_Nanoseconds) * 1e-9; }
	// Returns duration in milliseconds
	constexpr float64 ToMillisecondsF64() const { return float64(m_Nanoseconds) * 1e-6; }
	// Returns duration in microseconds
	constexpr float64 ToMicrosecondsF64() const { return float64(m_Nanoseconds) * 1e-3; }
	// Returns duration in nanoseconds as floating point
	constexpr float64 ToNanosecondsF64() const { return float64(m_Nanoseconds); }
	// Returns duration in seconds, truncated to integer
	constexpr int64 ToSecondsI64() const { return m_Nanoseconds / 1000000000LL; }
	// Returns duration in milliseconds, truncated to integer
	constexpr int64 ToMillisecondsI64() const { return m_Nanoseconds / 1000000LL; }
	// Returns duration in microseconds, truncated to integer
	constexpr int64 ToMicrosecondsI64() const { return m_Nanoseconds / 1000LL; }
	// Returns duration in nanoseconds
	constexpr int64 ToNanosecondsI64() const { return m_Nanoseconds; }

	// Returns the number of whole Intervals contained in this duration, truncated toward zero
	constexpr int64 CountIntervals(const FDuration& Interval) const { return m_Nanoseconds / Interval.m_Nanoseconds; }

	// Returns true if duration is zero
	constexpr bool IsZero() const { return m_Nanoseconds == 0; }
	// Returns true if duration is greater than zero
	constexpr bool IsPositive() const { return m_Nanoseconds > 0; }
	// Returns true if duration is less than zero
	constexpr bool IsNegative() const { return m_Nanoseconds < 0; }

	// Arithmetic operators
	constexpr FDuration operator - () const { return FromNanosecondsI64(-m_Nanoseconds); }
	constexpr FDuration operator + (const FDuration& Other) const { return FromNanosecondsI64(m_Nanoseconds + Other.m_Nanoseconds); }
	constexpr FDuration operator - (const FDuration& Other) const { return FromNanosecondsI64(m_Nanoseconds - Other.m_Nanoseconds); }
	constexpr FDuration operator * (const int64 Factor) const { return FromNanosecondsI64(m_Nanoseconds * Factor); }
	constexpr FDuration operator / (const int64 Divisor) const { return FromNanosecondsI64(m_Nanoseconds / Divisor); }
	constexpr FDuration operator % (const FDuration& Other) const { return FromNanosecondsI64(m_Nanoseconds % Other.m_Nanoseconds); }
	constexpr FDuration& operator += (const FDuration& Other) { m_Nanoseconds += Other.m_Nanoseconds; return *this; }
	constexpr FDuration& operator -= (const FDuration& Other) { m_Nanoseconds -= Other.m_Nanoseconds; return *this; }

	// Comparison operators
	constexpr bool operator == (const FDuration& Other) const { return m_Nanoseconds == Other.m_Nanoseconds; }
	constexpr bool operator != (const FDuration& Other) const { return m_Nanoseconds != Other.m_Nanoseconds; }
	constexpr bool operator <  (const FDuration& Other) const { return m_Nanoseconds <  Other.m_Nanoseconds; }
	constexpr bool operator <= (const FDuration& Other) const { return m_Nanoseconds <= Other.m_Nanoseconds; }
	constexpr bool operator >  (const FDuration& Other) const { return m_Nanoseconds >  Other.m_Nanoseconds; }
	constexpr bool operator >= (const FDuration& Other) const { return m_Nanoseconds >= Other.m_Nanoseconds; }

	// Deserialize
	friend FReader& operator >> (FReader&, FDuration&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FDuration&);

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
	// Construct zero time
	constexpr FTime() : m_Nanoseconds(0) { }
	// Default destructor
	~FTime() = default;

	// Construct from seconds
	static constexpr FTime FromSecondsF64(float64 Seconds) { return FromNanosecondsI64(int64(Seconds * 1e9)); }
	// Construct from whole seconds
	static constexpr FTime FromSecondsI64(int64 Seconds) { return FromNanosecondsI64(Seconds * 1000000000LL); }
	// Construct from milliseconds
	static constexpr FTime FromMillisecondsF64(float64 Milliseconds) { return FromNanosecondsI64(int64(Milliseconds * 1e6)); }
	// Construct from whole milliseconds
	static constexpr FTime FromMillisecondsI64(int64 Milliseconds) { return FromNanosecondsI64(Milliseconds * 1000000LL); }
	// Construct from microseconds
	static constexpr FTime FromMicrosecondsF64(float64 Microseconds) { return FromNanosecondsI64(int64(Microseconds * 1e3)); }
	// Construct from whole microseconds
	static constexpr FTime FromMicrosecondsI64(int64 Microseconds) { return FromNanosecondsI64(Microseconds * 1000LL); }
	// Construct from nanoseconds
	static constexpr FTime FromNanosecondsI64(int64 Nanoseconds) { FTime t; t.m_Nanoseconds = Nanoseconds; return t; }

	// Arithmetic operators
	constexpr FDuration operator - (const FTime& Other) const { return FDuration::FromNanosecondsI64(m_Nanoseconds - Other.m_Nanoseconds); }
	constexpr FTime operator + (const FDuration& D) const { return FromNanosecondsI64(m_Nanoseconds + D.ToNanosecondsI64()); }
	constexpr FTime operator - (const FDuration& D) const { return FromNanosecondsI64(m_Nanoseconds - D.ToNanosecondsI64()); }
	constexpr FTime& operator += (const FDuration& D) { m_Nanoseconds += D.ToNanosecondsI64(); return *this; }
	constexpr FTime& operator -= (const FDuration& D) { m_Nanoseconds -= D.ToNanosecondsI64(); return *this; }

	// Comparison operators
	constexpr bool operator == (const FTime& Other) const { return m_Nanoseconds == Other.m_Nanoseconds; }
	constexpr bool operator != (const FTime& Other) const { return m_Nanoseconds != Other.m_Nanoseconds; }
	constexpr bool operator <  (const FTime& Other) const { return m_Nanoseconds <  Other.m_Nanoseconds; }
	constexpr bool operator <= (const FTime& Other) const { return m_Nanoseconds <= Other.m_Nanoseconds; }
	constexpr bool operator >  (const FTime& Other) const { return m_Nanoseconds >  Other.m_Nanoseconds; }
	constexpr bool operator >= (const FTime& Other) const { return m_Nanoseconds >= Other.m_Nanoseconds; }

	// Deserialize
	friend FReader& operator >> (FReader&, FTime&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FTime&);

private:
	int64 m_Nanoseconds;
};
