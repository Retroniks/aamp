// ----------------------------------------------------------------
// File: ui_propertyunit.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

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
	// Format a base-unit value as text and suffix
	static void Format(LType Type, float32 Value, FString& rText, FString& rSuffix);
};
