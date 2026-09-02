// ----------------------------------------------------------------
// File: ui_propertyunit.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/time/timeofday.h>

class FString;

// ----------------------------------------------------------------
// Class:		FPropertyUnit
// Description:	Parses and presents unit-aware property values
// ----------------------------------------------------------------
class FPropertyUnit
{
public:
	enum LType
	{
		TYPE_NONE,
		TYPE_DISTANCE,
		TYPE_CLOCK,
		TYPE_DURATION
	};

	// Convert a template unit name to a unit type
	static bool GetTypeFromString(const FString& Text, LType& rType);
	// Parse text into a base-unit value
	static bool Parse(LType Type, const FString& Text, float32& rValue);
	// Parse text into a time of day
	static bool Parse(LType Type, const FString& Text, FTimeOfDay& rValue);
	// Format a base-unit value as text and suffix
	static void Format(LType Type, float32 Value, FString& rText, FString& rSuffix);
	// Format a time of day as text and suffix
	static void Format(LType Type, FTimeOfDay Value, FString& rText, FString& rSuffix);
};
