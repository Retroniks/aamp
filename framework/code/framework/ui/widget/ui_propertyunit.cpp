// ----------------------------------------------------------------
// File: ui_propertyunit.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/container/stringtools.h>
#include "ui_propertyunit.h"

// ----------------------------------------------------------------
// Function:	ParseNumberAndSuffix
// Description:	N/A
// ----------------------------------------------------------------
static bool ParseNumberAndSuffix(const FString& Text, float32& rNumber, const char*& rpSuffix)
{
	const char* pEnd = nullptr;
	if (!FStringTools::ParseFloat32Prefix(Text.GetPtr(), rNumber, pEnd))
		return false;

	rpSuffix = FStringTools::SkipWhitespace(pEnd);

	return true;
}

// ----------------------------------------------------------------
// Function:	ParseDistance
// Description:	N/A
// ----------------------------------------------------------------
static bool ParseDistance(const FString& Text, float32& rMetres)
{
	float32 Number;
	const char* pSuffix = nullptr;
	if (!ParseNumberAndSuffix(Text, Number, pSuffix))
		return false;

	if (pSuffix[0] == 0 || FStringTools::Compare(pSuffix, "m") == 0)
		rMetres = Number;
	else if (FStringTools::Compare(pSuffix, "cm") == 0)
		rMetres = Number * 0.01f;
	else if (FStringTools::Compare(pSuffix, "mm") == 0)
		rMetres = Number * 0.001f;
	else
		return false;

	return FStringTools::IsFinite(rMetres);
}

// ----------------------------------------------------------------
// Function:	ParseClock
// Description:	N/A
// ----------------------------------------------------------------
static bool ParseClock(const FString& Text, float32& rHours)
{
	int32 Hour;
	const char* pEnd = nullptr;
	if (FStringTools::ParseInt32Prefix(Text.GetPtr(), Hour, pEnd) && *pEnd == ':')
	{
		int32 Minute;
		const char* pMinuteEnd = nullptr;
		if (!FStringTools::ParseInt32Prefix(pEnd + 1, Minute, pMinuteEnd) || *FStringTools::SkipWhitespace(pMinuteEnd) != 0 || Hour < 0 || Hour > 24 || Minute < 0 || Minute >= 60 || (Hour == 24 && Minute != 0))
			return false;

		rHours = float32(Hour) + float32(Minute) / 60.0f;
		return true;
	}

	float32 Hours;
	const char* pSuffix = nullptr;
	if (!ParseNumberAndSuffix(Text, Hours, pSuffix) || (pSuffix[0] != 0 && FStringTools::Compare(pSuffix, "h") != 0) || Hours < 0.0f || Hours > 24.0f)
		return false;

	rHours = Hours;
	return true;
}

// ----------------------------------------------------------------
// Function:	ParseDuration
// Description:	N/A
// ----------------------------------------------------------------
static bool ParseDuration(const FString& Text, float32& rSeconds)
{
	float32 Number;
	const char* pSuffix = nullptr;
	if (!ParseNumberAndSuffix(Text, Number, pSuffix))
		return false;

	if (pSuffix[0] == 0 || FStringTools::Compare(pSuffix, "s") == 0)
		rSeconds = Number;
	else if (FStringTools::Compare(pSuffix, "ms") == 0)
		rSeconds = Number * 0.001f;
	else if (FStringTools::Compare(pSuffix, "min") == 0)
		rSeconds = Number * 60.0f;
	else if (FStringTools::Compare(pSuffix, "h") == 0)
		rSeconds = Number * 3600.0f;
	else
		return false;

	return FStringTools::IsFinite(rSeconds);
}

// ----------------------------------------------------------------
// Function:	GetTypeFromString
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUnit::GetTypeFromString(const FString& Text, LType& rType)
{
	if (Text == "Distance")
		rType = TYPE_DISTANCE;
	else if (Text == "Clock")
		rType = TYPE_CLOCK;
	else if (Text == "Duration")
		rType = TYPE_DURATION;
	else
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	Parse
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUnit::Parse(LType Type, const FString& Text, float32& rValue)
{
	if (Type == TYPE_DISTANCE)
		return ParseDistance(Text, rValue);
	if (Type == TYPE_CLOCK)
		return ParseClock(Text, rValue);
	if (Type == TYPE_DURATION)
		return ParseDuration(Text, rValue);

	return false;
}

// ----------------------------------------------------------------
// Function:	Format
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUnit::Format(LType Type, float32 Value, FString& rText, FString& rSuffix)
{
	if (Type == TYPE_DISTANCE)
	{
		const float32 AbsMetres = FMath::Abs(Value);
		if (AbsMetres >= 1.0f || AbsMetres == 0.0f)
		{
			rText = FStringFormat("%g", Value);
			rSuffix = " m";
		}
		else if (AbsMetres >= 0.01f)
		{
			rText = FStringFormat("%g", Value * 100.0f);
			rSuffix = " cm";
		}
		else
		{
			rText = FStringFormat("%g", Value * 1000.0f);
			rSuffix = " mm";
		}
	}
	else if (Type == TYPE_CLOCK)
	{
		const int TotalMinutes = FMath::RoundToInt32(Value * 60.0f);
		rText = FStringFormat("%02i:%02i", TotalMinutes / 60, TotalMinutes % 60);
		rSuffix = " h";
	}
	else if (Type == TYPE_DURATION)
	{
		const float32 AbsSeconds = FMath::Abs(Value);
		if (AbsSeconds >= 3600.0f)
		{
			rText = FStringFormat("%g", Value / 3600.0f);
			rSuffix = " h";
		}
		else if (AbsSeconds >= 60.0f)
		{
			rText = FStringFormat("%g", Value / 60.0f);
			rSuffix = " min";
		}
		else if (AbsSeconds >= 1.0f || AbsSeconds == 0.0f)
		{
			rText = FStringFormat("%g", Value);
			rSuffix = " s";
		}
		else
		{
			rText = FStringFormat("%g", Value * 1000.0f);
			rSuffix = " ms";
		}
	}
	else
		F_ASSERT_MSG(false, "Unsupported property unit");
}
