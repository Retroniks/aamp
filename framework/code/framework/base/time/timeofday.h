// ----------------------------------------------------------------
// File: timeofday.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>

class FString;

// ----------------------------------------------------------------
// Class:		FTimeOfDay
// Description:	Represents a time in a 24-hour clock with millisecond precision
// ----------------------------------------------------------------
class FTimeOfDay
{
	static constexpr int32 MILLISECONDS_PER_SECOND = 1000;
	static constexpr int32 MILLISECONDS_PER_MINUTE = 60 * MILLISECONDS_PER_SECOND;
	static constexpr int32 MILLISECONDS_PER_HOUR = 60 * MILLISECONDS_PER_MINUTE;
	static constexpr int32 MILLISECONDS_PER_DAY = 24 * MILLISECONDS_PER_HOUR;

public:
	// Construct midnight
	constexpr FTimeOfDay() : m_Milliseconds(0) { }
	// Default destructor
	~FTimeOfDay() = default;

	// Construct a time of day from its components, which must be in range
	static constexpr FTimeOfDay FromComponents(int32 Hour, int32 Minute, int32 Second, int32 Millisecond = 0);
	// Construct a time of day from milliseconds since midnight, which must be in range
	static constexpr FTimeOfDay FromMilliseconds(int32 Milliseconds);

	// Returns the duration since midnight
	constexpr FDuration ToDuration() const { return FDuration::FromMillisecondsI64(int64(m_Milliseconds)); }
	// Returns the time of day in hours
	constexpr float64 ToHoursF64() const { return float64(m_Milliseconds) / float64(MILLISECONDS_PER_HOUR); }
	// Returns the time of day in seconds
	constexpr float64 ToSecondsF64() const { return float64(m_Milliseconds) / float64(MILLISECONDS_PER_SECOND); }
	// Returns the time of day in milliseconds
	constexpr int32 ToMilliseconds() const { return m_Milliseconds; }

	// Returns the hour component
	constexpr int32 GetHour() const { return m_Milliseconds / MILLISECONDS_PER_HOUR; }
	// Returns the minute component
	constexpr int32 GetMinute() const { return m_Milliseconds / MILLISECONDS_PER_MINUTE % 60; }
	// Returns the second component
	constexpr int32 GetSecond() const { return m_Milliseconds / MILLISECONDS_PER_SECOND % 60; }
	// Returns the millisecond component
	constexpr int32 GetMillisecond() const { return m_Milliseconds % MILLISECONDS_PER_SECOND; }

	// Returns the time as a formatted string "hh:mm:ss.mmm"
	FString ToString() const;

	// Comparison operators
	constexpr bool operator == (const FTimeOfDay& Other) const { return m_Milliseconds == Other.m_Milliseconds; }
	constexpr bool operator != (const FTimeOfDay& Other) const { return m_Milliseconds != Other.m_Milliseconds; }
	constexpr bool operator <  (const FTimeOfDay& Other) const { return m_Milliseconds <  Other.m_Milliseconds; }
	constexpr bool operator <= (const FTimeOfDay& Other) const { return m_Milliseconds <= Other.m_Milliseconds; }
	constexpr bool operator >  (const FTimeOfDay& Other) const { return m_Milliseconds >  Other.m_Milliseconds; }
	constexpr bool operator >= (const FTimeOfDay& Other) const { return m_Milliseconds >= Other.m_Milliseconds; }

	// Deserialize
	friend FReader& operator >> (FReader&, FTimeOfDay&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FTimeOfDay&);

private:
	int32 m_Milliseconds;
};

// ----------------------------------------------------------------
// Function:	FromComponents
// Description:	N/A
// ----------------------------------------------------------------
constexpr FTimeOfDay FTimeOfDay::FromComponents(int32 Hour, int32 Minute, int32 Second, int32 Millisecond)
{
	F_ASSERT(Hour >= 0 && Hour < 24);
	F_ASSERT(Minute >= 0 && Minute < 60);
	F_ASSERT(Second >= 0 && Second < 60);
	F_ASSERT(Millisecond >= 0 && Millisecond < 1000);

	return FromMilliseconds(Hour * MILLISECONDS_PER_HOUR + Minute * MILLISECONDS_PER_MINUTE + Second * MILLISECONDS_PER_SECOND + Millisecond);
}

// ----------------------------------------------------------------
// Function:	FromMilliseconds
// Description:	N/A
// ----------------------------------------------------------------
constexpr FTimeOfDay FTimeOfDay::FromMilliseconds(int32 Milliseconds)
{
	F_ASSERT(Milliseconds >= 0 && Milliseconds < MILLISECONDS_PER_DAY);

	FTimeOfDay TimeOfDay;
	TimeOfDay.m_Milliseconds = Milliseconds;
	return TimeOfDay;
}
