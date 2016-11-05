// ----------------------------------------------------------------
// File: time.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FTime
// Description: N/A
// ----------------------------------------------------------------
class FTime
{
public:
	// Construct zero time
	FTime() : m_Time(0.0) { }
	// Construct time from a fp64 value
	FTime(fp64 Time) : m_Time(Time) { }

	// Returns time as a fp64 value
	operator fp64 () const { return m_Time; }
	// Returns time as a fp64 value
	operator fp64& () { return m_Time; }

	// Represents the origin of time, a very long time ago
	static FTime ms_Origin;

private:
	fp64 m_Time;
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
