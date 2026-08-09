// ----------------------------------------------------------------
// File: unittest_propertyunit.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/ui/widget/ui_propertyunit.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	NearlyEqual
// Description:	N/A
// ----------------------------------------------------------------
static bool NearlyEqual(float64 A, float64 B, float64 Tolerance)
{
	const float64 Difference = A - B;
	return Difference < Tolerance && -Difference < Tolerance;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_PropertyUnit
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_PropertyUnit()
{
	// Test unit names
	{
		FPropertyUnit::LType Type = FPropertyUnit::TYPE_NONE;
		if (!FPropertyUnit::GetTypeFromString("Distance", Type) || Type != FPropertyUnit::TYPE_DISTANCE)
			return __LINE__;
		if (!FPropertyUnit::GetTypeFromString("Clock", Type) || Type != FPropertyUnit::TYPE_CLOCK)
			return __LINE__;
		if (!FPropertyUnit::GetTypeFromString("Duration", Type) || Type != FPropertyUnit::TYPE_DURATION)
			return __LINE__;
		if (FPropertyUnit::GetTypeFromString("TimeOfDay", Type))
			return __LINE__;
	}

	// Test metric distance formatting and parsing
	{
		FString Text;
		FString Suffix;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DISTANCE, 1.0f, Text, Suffix);
		if (Text != "1" || Suffix != " m")
			return __LINE__;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DISTANCE, 0.1f, Text, Suffix);
		if (Text != "10" || Suffix != " cm")
			return __LINE__;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DISTANCE, 0.001f, Text, Suffix);
		if (Text != "1" || Suffix != " mm")
			return __LINE__;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DISTANCE, 0.0001f, Text, Suffix);
		if (Text != "0.1" || Suffix != " mm")
			return __LINE__;

		float32 Metres = 0.0f;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_DISTANCE, "10 cm", Metres) || !NearlyEqual(Metres, 0.1, 1e-6))
			return __LINE__;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_DISTANCE, "0.1m", Metres) || !NearlyEqual(Metres, 0.1, 1e-6))
			return __LINE__;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_DISTANCE, "10", Metres) || !NearlyEqual(Metres, 10.0, 1e-6))
			return __LINE__;
		if (FPropertyUnit::Parse(FPropertyUnit::TYPE_DISTANCE, "10 km", Metres))
			return __LINE__;
	}

	// Test clock formatting and parsing
	{
		FString Text;
		FString Suffix;
		FPropertyUnit::Format(FPropertyUnit::TYPE_CLOCK, 10.5f, Text, Suffix);
		if (Text != "10:30" || Suffix != " h")
			return __LINE__;
		FPropertyUnit::Format(FPropertyUnit::TYPE_CLOCK, 24.0f, Text, Suffix);
		if (Text != "24:00" || Suffix != " h")
			return __LINE__;

		float32 Hours = 0.0f;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_CLOCK, "10:30", Hours) || !NearlyEqual(Hours, 10.5, 1e-6))
			return __LINE__;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_CLOCK, "10.5 h", Hours) || !NearlyEqual(Hours, 10.5, 1e-6))
			return __LINE__;
		if (FPropertyUnit::Parse(FPropertyUnit::TYPE_CLOCK, "10:60", Hours) || FPropertyUnit::Parse(FPropertyUnit::TYPE_CLOCK, "24:01", Hours))
			return __LINE__;
	}

	// Test duration formatting and parsing
	{
		FString Text;
		FString Suffix;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DURATION, 0.5f, Text, Suffix);
		if (Text != "500" || Suffix != " ms")
			return __LINE__;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DURATION, 90.0f, Text, Suffix);
		if (Text != "1.5" || Suffix != " min")
			return __LINE__;
		FPropertyUnit::Format(FPropertyUnit::TYPE_DURATION, 7200.0f, Text, Suffix);
		if (Text != "2" || Suffix != " h")
			return __LINE__;

		float32 Seconds = 0.0f;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_DURATION, "500ms", Seconds) || !NearlyEqual(Seconds, 0.5, 1e-6))
			return __LINE__;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_DURATION, "10 min", Seconds) || !NearlyEqual(Seconds, 600.0, 1e-6))
			return __LINE__;
		if (!FPropertyUnit::Parse(FPropertyUnit::TYPE_DURATION, "1h", Seconds) || !NearlyEqual(Seconds, 3600.0, 1e-6))
			return __LINE__;
		if (FPropertyUnit::Parse(FPropertyUnit::TYPE_DURATION, "1 day", Seconds))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FPropertyUnit", nullptr, FUnitTest_PropertyUnit);
