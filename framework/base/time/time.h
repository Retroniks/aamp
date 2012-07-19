// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: time.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTime
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

private:
	fp64 m_Time;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTimestamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTimestamp
{
public:
	// Construct timestamp from current time
	FTimestamp() { Snapshot(); }
	// Create timestamp from current time
	void Snapshot();
	// Returns elapsed time since the last snapshot
	operator FTime () const;

private:
	FTime m_Time;
};