// ----------------------------------------------------------------
// File: unittest_time.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/io/stream.h>
#include <framework/base/platform/platform.h>
#include <framework/base/time/serialize.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_TimeDuration
// Description:	Test FDuration construction and conversion
// ----------------------------------------------------------------
static int FUnitTest_TimeDuration()
{
	// Test that every unit constructor agrees on one second
	{
		const FDuration Second = FDuration::FromSecondsI64(1);
		if (Second != FDuration::FromSecondsF64(1.0) || Second != FDuration::FromMillisecondsI64(1000) || Second != FDuration::FromMicrosecondsI64(1000000) || Second != FDuration::FromNanosecondsI64(1000000000LL))
			return __LINE__;

		if (Second.ToSecondsI64() != 1 || Second.ToMillisecondsI64() != 1000 || Second.ToMicrosecondsI64() != 1000000 || Second.ToNanosecondsI64() != 1000000000LL)
			return __LINE__;
	}

	// Test sign and zero queries
	{
		if (!FDuration().IsZero() || FDuration().IsPositive() || FDuration().IsNegative())
			return __LINE__;

		const FDuration Negative = -FDuration::FromSecondsI64(2);
		if (!Negative.IsNegative() || Negative.ToSecondsI64() != -2)
			return __LINE__;
	}

	// Test arithmetic and interval counting
	{
		const FDuration Total = FDuration::FromMillisecondsI64(2500);
		if (Total.CountIntervals(FDuration::FromSecondsI64(1)) != 2)
			return __LINE__;
		if (Total % FDuration::FromSecondsI64(1) != FDuration::FromMillisecondsI64(500))
			return __LINE__;

		FDuration Accumulated = FDuration::FromSecondsI64(3);
		Accumulated -= FDuration::FromSecondsI64(1);
		if (Accumulated != FDuration::FromSecondsI64(2))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Time", "FDuration", FUnitTest_TimeDuration);

// ----------------------------------------------------------------
// Function:	FUnitTest_TimeTime
// Description:	Test FTime arithmetic against FDuration
// ----------------------------------------------------------------
static int FUnitTest_TimeTime()
{
	const FTime Start = FTime::FromSecondsI64(10);
	const FTime End = Start + FDuration::FromMillisecondsI64(1500);

	if (End - Start != FDuration::FromMillisecondsI64(1500))
		return __LINE__;
	if (!(Start < End) || !(End > Start) || Start == End)
		return __LINE__;

	FTime Moving = Start;
	Moving += FDuration::FromSecondsI64(5);
	if (Moving - Start != FDuration::FromSecondsI64(5))
		return __LINE__;

	Moving -= FDuration::FromSecondsI64(5);
	if (Moving != Start)
		return __LINE__;

	// A zero time is the unspecified epoch, so only differences are meaningful
	if (FTime::FromSecondsI64(0) != FTime())
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("Time", "FTime", FUnitTest_TimeTime);

// ----------------------------------------------------------------
// Function:	FUnitTest_TimeOfDay
// Description:	Test FTimeOfDay components, conversion and formatting
// ----------------------------------------------------------------
static int FUnitTest_TimeOfDay()
{
	// Test midnight, which is the default value
	{
		const FTimeOfDay Midnight;
		if (Midnight.ToMilliseconds() != 0 || Midnight.GetHour() != 0 || Midnight.GetMinute() != 0 || Midnight.GetSecond() != 0 || Midnight.GetMillisecond() != 0)
			return __LINE__;
		if (Midnight != FTimeOfDay::FromComponents(0, 0, 0, 0))
			return __LINE__;
		if (Midnight.ToString() != "00:00:00.000")
			return __LINE__;
	}

	// Test the last representable instant of a day
	{
		const FTimeOfDay LastInstant = FTimeOfDay::FromComponents(23, 59, 59, 999);
		if (LastInstant.GetHour() != 23 || LastInstant.GetMinute() != 59 || LastInstant.GetSecond() != 59 || LastInstant.GetMillisecond() != 999)
			return __LINE__;
		if (LastInstant.ToMilliseconds() != 86399999)
			return __LINE__;
		if (LastInstant.ToString() != "23:59:59.999")
			return __LINE__;
	}

	// Test component decomposition and duration conversion
	{
		const FTimeOfDay Noon = FTimeOfDay::FromComponents(12, 0, 0);
		if (Noon.ToMilliseconds() != 43200000)
			return __LINE__;
		if (Noon.ToDuration() != FDuration::FromSecondsI64(43200))
			return __LINE__;
		if (Noon.ToHoursF64() != 12.0 || Noon.ToSecondsF64() != 43200.0)
			return __LINE__;

		const FTimeOfDay Detailed = FTimeOfDay::FromComponents(10, 30, 15, 250);
		if (Detailed != FTimeOfDay::FromMilliseconds(37815250))
			return __LINE__;
		if (Detailed.ToString() != "10:30:15.250")
			return __LINE__;
	}

	// Test ordering
	{
		if (!(FTimeOfDay::FromComponents(9, 0, 0) < FTimeOfDay::FromComponents(9, 0, 1)))
			return __LINE__;
		if (!(FTimeOfDay::FromComponents(9, 59, 59) < FTimeOfDay::FromComponents(10, 0, 0)))
			return __LINE__;
		if (!(FTimeOfDay::FromComponents(12, 0, 0) >= FTimeOfDay::FromComponents(12, 0, 0)))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Time", "FTimeOfDay", FUnitTest_TimeOfDay);

// ----------------------------------------------------------------
// Function:	FUnitTest_TimeDate
// Description:	Test FDate components, leap years, ordering and formatting
// ----------------------------------------------------------------
static int FUnitTest_TimeDate()
{
	// Test that the default date is the unset sentinel
	{
		const FDate Unset;
		if (Unset.IsValid())
			return __LINE__;
		if (Unset >= FDate::FromComponents(1, 1, 1))
			return __LINE__;
	}

	// Test components and formatting
	{
		const FDate Date = FDate::FromComponents(2026, 9, 1);
		if (Date.GetYear() != 2026 || Date.GetMonth() != 9 || Date.GetDay() != 1)
			return __LINE__;
		if (!Date.IsValid())
			return __LINE__;
		if (Date.ToString() != "2026-09-01")
			return __LINE__;

		const FDate Earliest = FDate::FromComponents(1, 1, 1);
		if (Earliest.ToString() != "0001-01-01")
			return __LINE__;

		const FDate December = FDate::FromComponents(2026, 12, 31);
		if (December.GetMonth() != 12 || December.GetDay() != 31)
			return __LINE__;
		if (December.ToString() != "2026-12-31")
			return __LINE__;
	}

	// Test leap years and month lengths
	{
		if (!FDate::IsLeapYear(2024) || !FDate::IsLeapYear(2000) || FDate::IsLeapYear(2025) || FDate::IsLeapYear(1900) || FDate::IsLeapYear(2100))
			return __LINE__;

		if (FDate::GetDaysInMonth(2024, 2) != 29 || FDate::GetDaysInMonth(2100, 2) != 28)
			return __LINE__;
		if (FDate::GetDaysInMonth(2026, 1) != 31 || FDate::GetDaysInMonth(2026, 4) != 30)
			return __LINE__;

		// A leap day is only constructible in a leap year
		const FDate LeapDay = FDate::FromComponents(2024, 2, 29);
		if (LeapDay.GetDay() != 29 || LeapDay.ToString() != "2024-02-29")
			return __LINE__;
	}

	// Test that ordering is chronological across every component boundary
	{
		if (!(FDate::FromComponents(2026, 9, 1) < FDate::FromComponents(2026, 9, 2)))
			return __LINE__;
		if (!(FDate::FromComponents(2026, 9, 30) < FDate::FromComponents(2026, 10, 1)))
			return __LINE__;
		if (!(FDate::FromComponents(2026, 12, 31) < FDate::FromComponents(2027, 1, 1)))
			return __LINE__;
		if (!(FDate::FromComponents(2026, 9, 1) == FDate::FromComponents(2026, 9, 1)))
			return __LINE__;
		if (!(FDate::FromComponents(2027, 1, 1) > FDate::FromComponents(2026, 12, 31)))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("Time", "FDate", FUnitTest_TimeDate);

// ----------------------------------------------------------------
// Function:	FUnitTest_TimeSerialize
// Description:	Test serialization round-trip of every time value type
// ----------------------------------------------------------------
static int FUnitTest_TimeSerialize()
{
	const FDuration Duration = FDuration::FromMillisecondsI64(1234567);
	const FTime Time = FTime::FromMicrosecondsI64(89012345);
	const FTimeOfDay TimeOfDay = FTimeOfDay::FromComponents(10, 30, 15, 250);
	const FDate Date = FDate::FromComponents(2026, 9, 1);

	FMemoryWriter Writer;
	Writer << Duration << Time << TimeOfDay << Date;

	FMemoryReader Reader(Writer, "");
	FDuration ReadDuration;
	FTime ReadTime;
	FTimeOfDay ReadTimeOfDay;
	FDate ReadDate;
	Reader >> ReadDuration >> ReadTime >> ReadTimeOfDay >> ReadDate;

	if (ReadDuration != Duration)
		return __LINE__;
	if (ReadTime != Time)
		return __LINE__;
	if (ReadTimeOfDay != TimeOfDay)
		return __LINE__;
	if (ReadDate != Date)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("Time", "Serialize", FUnitTest_TimeSerialize);

// ----------------------------------------------------------------
// Function:	FUnitTest_TimePlatformClock
// Description:	Test that the platform clocks report sane values
// ----------------------------------------------------------------
static int FUnitTest_TimePlatformClock()
{
	// A single sample must yield a coherent date and time of day
	FDate Today;
	FTimeOfDay Now;
	if (!FPlatform::GetLocalDateAndTime(Today, Now))
		return __LINE__;

	// A failed calendar conversion reports false, so a plausible year proves the components are real
	if (Today.GetYear() < 2020 || Today.GetYear() > 2200)
		return __LINE__;
	if (Today.GetMonth() < 1 || Today.GetMonth() > 12)
		return __LINE__;
	if (Today.GetDay() < 1 || Today.GetDay() > FDate::GetDaysInMonth(Today.GetYear(), Today.GetMonth()))
		return __LINE__;
	if (Now.ToMilliseconds() < 0 || Now.ToMilliseconds() >= 86400000)
		return __LINE__;

	// The frequency is the platform's own rate, so it can only be required to be usable
	const uint64 Frequency = FPlatform::GetPerformanceFrequency();
	if (Frequency == 0)
		return __LINE__;

	// The clock must be monotonic and must advance by roughly the requested duration
	const uint64 CounterBefore = FPlatform::GetPerformanceCounter();
	const FTime Before = FPlatform::GetMonotonicTime();
	FPlatform::ThreadSleep(FDuration::FromMillisecondsI64(50));
	const FDuration Slept = FPlatform::GetMonotonicTime() - Before;
	const uint64 CounterDelta = FPlatform::GetPerformanceCounter() - CounterBefore;
	if (Slept.IsNegative() || Slept < FDuration::FromMillisecondsI64(25) || Slept > FDuration::FromSecondsI64(5))
		return __LINE__;

	// The performance counter must also advance by roughly the requested duration
	const int64 CounterNanoseconds = int64(CounterDelta / Frequency) * 1000000000LL + int64(CounterDelta % Frequency * 1000000000ULL / Frequency);
	const FDuration CounterElapsed = FDuration::FromNanosecondsI64(CounterNanoseconds);
	if (CounterElapsed < FDuration::FromMillisecondsI64(25) || CounterElapsed > FDuration::FromSecondsI64(5))
		return __LINE__;

	// A zero sleep must return promptly rather than being treated as unsigned
	const FTime BeforeZero = FPlatform::GetMonotonicTime();
	FPlatform::ThreadSleep(FDuration());
	if ((FPlatform::GetMonotonicTime() - BeforeZero) > FDuration::FromSecondsI64(1))
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER_FLAGS("Time", "PlatformClock", FUnitTest_TimePlatformClock, F_UNITTEST_FLAG_NON_HERMETIC);
