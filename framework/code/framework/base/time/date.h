// ----------------------------------------------------------------
// File: date.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FReader;
class FWriter;
class FString;

// ----------------------------------------------------------------
// Class:		FDate
// Description:	Represents a date in the proleptic Gregorian calendar
// ----------------------------------------------------------------
class FDate
{
	static constexpr int32 MONTH_MULTIPLIER = 100;
	static constexpr int32 YEAR_MULTIPLIER = 10000;
	static constexpr int32 MAX_YEAR = 214748;

public:
	// Construct zero date, which does not represent a valid calendar date
	constexpr FDate() : m_Date(0) { }
	// Default destructor
	~FDate() = default;

	// Construct a date from its components, which must form a valid calendar date
	static constexpr FDate FromComponents(int32 Year, int32 Month, int32 Day);

	// Returns the date as a formatted string "yyyy-mm-dd"
	FString ToString() const;

	// Returns the year component
	constexpr int32 GetYear() const { return m_Date / YEAR_MULTIPLIER; }
	// Returns the month component where one is January
	constexpr int32 GetMonth() const { return m_Date / MONTH_MULTIPLIER % MONTH_MULTIPLIER; }
	// Returns the day of month component where one is the first day
	constexpr int32 GetDay() const { return m_Date % MONTH_MULTIPLIER; }

	// Returns true if this date represents a valid calendar date
	constexpr bool IsValid() const { return m_Date != 0; }

	// Comparison operators
	constexpr bool operator == (const FDate& Other) const { return m_Date == Other.m_Date; }
	constexpr bool operator != (const FDate& Other) const { return m_Date != Other.m_Date; }
	constexpr bool operator <  (const FDate& Other) const { return m_Date <  Other.m_Date; }
	constexpr bool operator <= (const FDate& Other) const { return m_Date <= Other.m_Date; }
	constexpr bool operator >  (const FDate& Other) const { return m_Date >  Other.m_Date; }
	constexpr bool operator >= (const FDate& Other) const { return m_Date >= Other.m_Date; }

	// Deserialize
	friend FReader& operator >> (FReader&, FDate&);
	// Serialize
	friend FWriter& operator << (FWriter&, const FDate&);

	// Returns true if the specified year is a leap year
	static constexpr bool IsLeapYear(int32 Year) { return Year % 4 == 0 && (Year % 100 != 0 || Year % 400 == 0); }
	// Returns the number of days in the specified month
	static constexpr int32 GetDaysInMonth(int32 Year, int32 Month);

private:
	int32 m_Date;
};

// ----------------------------------------------------------------
// Function:	FromComponents
// Description:	N/A
// ----------------------------------------------------------------
constexpr FDate FDate::FromComponents(int32 Year, int32 Month, int32 Day)
{
	F_ASSERT(Year >= 1 && Year <= MAX_YEAR);
	F_ASSERT(Month >= 1 && Month <= 12);
	F_ASSERT(Day >= 1 && Day <= GetDaysInMonth(Year, Month));

	FDate Date;
	Date.m_Date = Year * YEAR_MULTIPLIER + Month * MONTH_MULTIPLIER + Day;

	return Date;
}

// ----------------------------------------------------------------
// Function:	GetDaysInMonth
// Description:	N/A
// ----------------------------------------------------------------
constexpr int32 FDate::GetDaysInMonth(int32 Year, int32 Month)
{
	F_ASSERT(Month >= 1 && Month <= 12);

	if (Month == 2)
		return IsLeapYear(Year) ? 29 : 28;

	// April, June, September and November are the short months
	if (Month == 4 || Month == 6 || Month == 9 || Month == 11)
		return 30;

	return 31;
}
