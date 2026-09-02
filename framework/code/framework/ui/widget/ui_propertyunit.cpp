// ----------------------------------------------------------------
// File: ui_propertyunit.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/math/math.h>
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

	return FMath::IsFinite(rMetres);
}

// ----------------------------------------------------------------
// Function:	ParseClock
// Description:	N/A
// ----------------------------------------------------------------
static bool ParseClock(const FString& Text, FTimeOfDay& rTimeOfDay)
{
	int32 Hour;
	const char* pEnd = nullptr;
	if (!FStringTools::ParseInt32Prefix(Text.GetPtr(), Hour, pEnd) || *pEnd != ':')
		return false;

	int32 Minute;
	const char* pMinuteEnd = nullptr;
	if (!FStringTools::ParseInt32Prefix(pEnd + 1, Minute, pMinuteEnd))
		return false;

	int32 Second = 0;
	int32 Millisecond = 0;
	const char* pCurrent = pMinuteEnd;
	if (*pCurrent == ':')
	{
		const char* pSecondEnd = nullptr;
		if (!FStringTools::ParseInt32Prefix(pCurrent + 1, Second, pSecondEnd))
			return false;

		pCurrent = pSecondEnd;
		if (*pCurrent == '.')
		{
			pCurrent++;
			int nDigits = 0;
			while (FStringTools::IsNumeric(*pCurrent))
			{
				if (nDigits == 3)
					return false;

				Millisecond = Millisecond * 10 + *pCurrent - '0';
				nDigits++;
				pCurrent++;
			}

			if (nDigits == 0)
				return false;
			while (nDigits++ < 3)
				Millisecond *= 10;
		}
	}

	if (*FStringTools::SkipWhitespace(pCurrent) != 0 || Hour < 0 || Hour > 24 || Minute < 0 || Minute >= 60 || Second < 0 || Second >= 60)
		return false;

	// 24 is an alias for midnight so the end of a day can be typed
	if (Hour == 24)
		Hour = 0;

	rTimeOfDay = FTimeOfDay::FromComponents(Hour, Minute, Second, Millisecond);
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

	return FMath::IsFinite(rSeconds);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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
	if (Type == TYPE_DURATION)
		return ParseDuration(Text, rValue);

	return false;
}

// ----------------------------------------------------------------
// Function:	Parse
// Description:	N/A
// ----------------------------------------------------------------
bool FPropertyUnit::Parse(LType Type, const FString& Text, FTimeOfDay& rValue)
{
	if (Type == TYPE_CLOCK)
		return ParseClock(Text, rValue);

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

// ----------------------------------------------------------------
// Function:	Format
// Description:	N/A
// ----------------------------------------------------------------
void FPropertyUnit::Format(LType Type, FTimeOfDay Value, FString& rText, FString& rSuffix)
{
	if (Type != TYPE_CLOCK)
	{
		F_ASSERT_MSG(false, "Unsupported property unit");
		return;
	}

	rText = FStringFormat("%02i:%02i", Value.GetHour(), Value.GetMinute());
	if (Value.GetSecond() != 0 || Value.GetMillisecond() != 0)
	{
		rText += FStringFormat(":%02i", Value.GetSecond());
		if (Value.GetMillisecond() != 0)
			rText += FStringFormat(".%03i", Value.GetMillisecond());
	}
	rSuffix = " h";
}
