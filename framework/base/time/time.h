// ----------------------------------------------------------------
// File: time.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FTime
// Description: Represents a duration or point in time, stored internally as seconds
// ----------------------------------------------------------------
class FTime
{
public:
	// Construct zero time
	FTime() : m_Time(0.0) { }

	// Construct from seconds
	static FTime FromSeconds(float64 Seconds) { FTime t; t.m_Time = Seconds; return t; }
	// Construct from milliseconds
	static FTime FromMilliseconds(float64 Milliseconds) { FTime t; t.m_Time = Milliseconds / 1000.0; return t; }
	// Construct from microseconds
	static FTime FromMicroseconds(float64 Microseconds) { FTime t; t.m_Time = Microseconds / 1000000.0; return t; }

	// Returns time in seconds
	float64 ToSeconds() const { return m_Time; }
	// Returns time in milliseconds
	float64 ToMilliseconds() const { return m_Time * 1000.0; }
	// Returns time in microseconds
	float64 ToMicroseconds() const { return m_Time * 1000000.0; }

	// Arithmetic operators
	FTime operator - () const { return FromSeconds(-m_Time); }
	FTime operator + (const FTime& Other) const { return FromSeconds(m_Time + Other.m_Time); }
	FTime operator - (const FTime& Other) const { return FromSeconds(m_Time - Other.m_Time); }
	FTime operator * (float64 Scalar) const { return FromSeconds(m_Time * Scalar); }
	FTime operator / (float64 Scalar) const { return FromSeconds(m_Time / Scalar); }
	FTime& operator += (const FTime& Other) { m_Time += Other.m_Time; return *this; }
	FTime& operator -= (const FTime& Other) { m_Time -= Other.m_Time; return *this; }

	// Comparison operators
	bool operator == (const FTime& Other) const { return m_Time == Other.m_Time; }
	bool operator != (const FTime& Other) const { return m_Time != Other.m_Time; }
	bool operator < (const FTime& Other) const { return m_Time < Other.m_Time; }
	bool operator <= (const FTime& Other) const { return m_Time <= Other.m_Time; }
	bool operator > (const FTime& Other) const { return m_Time > Other.m_Time; }
	bool operator >= (const FTime& Other) const { return m_Time >= Other.m_Time; }

	// Represents the origin of time, a very long time ago
	static FTime ms_Origin;

private:
	float64 m_Time;
};

// ----------------------------------------------------------------
// Class:		FTimestamp
// Description: N/A
// ----------------------------------------------------------------
class FTimestamp
{
public:
	// Construct timestamp from ancient time
	FTimestamp() { m_Time = FTime::ms_Origin; }
	// Construct from FTime
	FTimestamp(FTime Time) : m_Time(Time) { }

	// Create timestamp from current time
	void Snapshot();
	// Returns elapsed time since the last snapshot
	FTime GetTimeSince() const;

private:
	FTime m_Time;
};
