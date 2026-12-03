// ----------------------------------------------------------------
// File: colorlookuptable.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/streamutil.h>
#include "colorlookuptable.h"

constexpr int MAX_COLOR_LOOKUP_SIZE = 64;
constexpr fint MAX_COLOR_LOOKUP_FILE_SIZE = 16 * 1024 * 1024;

// ----------------------------------------------------------------
// Function:	IsLineEnd
// Description:	Returns true if only whitespace or a comment remains
// ----------------------------------------------------------------
static bool IsLineEnd(const char* pText)
{
	pText = FStringTools::SkipWhitespace(pText);

	return *pText == '\0' || *pText == '#';
}

// ----------------------------------------------------------------
// Function:	ParseKeyword
// Description:	Skips the keyword, returns false if the text does not start with it
// ----------------------------------------------------------------
static bool ParseKeyword(const char*& rpText, const char* pKeyword)
{
	const int Length = FStringTools::Length(pKeyword);
	const bool bMatch = FStringTools::Compare(rpText, pKeyword, Length) == 0;
	if (bMatch)
		rpText += Length;

	return bMatch;
}

// ----------------------------------------------------------------
// Function:	ParseColor
// Description:	Parses three normalized values that end the line
// ----------------------------------------------------------------
static bool ParseColor(const char* pText, vec4& rColor)
{
	vec4 Color;
	for (int i = 0; i < 3; i++)
	{
		if (!FStringTools::ParseFloat32Prefix(pText, Color[i], pText) || Color[i] < 0.0f || Color[i] > 1.0f)
			return false;
	}

	if (!IsLineEnd(pText))
		return false;

	rColor = Color;

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Read
// Description:	Reads a normalized 3D .cube lookup table
// ----------------------------------------------------------------
bool FColorLookupTable::Read(FReader& rReader)
{
	if (rReader.GetSize() > MAX_COLOR_LOOKUP_FILE_SIZE)
		return false;

	FString Line;
	FArray<vec4> Colors;
	int Size = 0;
	int Count = 0;

	while (FStreamUtil::ReadLine(rReader, Line))
	{
		const char* pText = FStringTools::SkipWhitespace(Line.GetPtr());
		if (IsLineEnd(pText))
			continue;

		// Header keywords must come before the table data
		const bool bHeader = Colors.IsEmpty();
		vec4 Value;

		if (ParseKeyword(pText, "TITLE "))
		{
			if (!bHeader)
				return false;
		}
		else if (ParseKeyword(pText, "LUT_3D_SIZE "))
		{
			const char* pEnd;
			if (Size != 0 || !FStringTools::ParseInt32Prefix(pText, Size, pEnd) || Size < 2 || Size > MAX_COLOR_LOOKUP_SIZE || !IsLineEnd(pEnd))
				return false;

			Count = Size * Size * Size;
			Colors.Reserve(Count);
		}
		else if (ParseKeyword(pText, "DOMAIN_MIN "))
		{
			// Lookup tables use the unit sRGB domain
			if (!bHeader || !ParseColor(pText, Value) || Value != vec4(0.0f, 0.0f, 0.0f, 0.0f))
				return false;
		}
		else if (ParseKeyword(pText, "DOMAIN_MAX "))
		{
			if (!bHeader || !ParseColor(pText, Value) || Value != vec4(1.0f, 1.0f, 1.0f, 0.0f))
				return false;
		}
		else
		{
			if (Colors.GetNum() >= Count || !ParseColor(pText, Value))
				return false;

			Colors.PushBack(Value);
		}
	}

	if (Count == 0 || Colors.GetNum() != Count)
		return false;

	m_Size = Size;
	m_Colors = FMove(Colors);

	return true;
}

// ----------------------------------------------------------------
// Function:	Sample
// Description:	Interpolates a color from the lookup table
// ----------------------------------------------------------------
v128 FColorLookupTable::Sample(v128 Color) const
{
	const int Last = m_Size - 1;
	const int aStrides[] = { 1, m_Size, m_Size * m_Size };
	const v128 Coords = v128::Mul(Color, v128::Scalar(float32(Last)));
	const v128 Position = v128::Cast_i32(Coords);

	alignas(16) int32 aPosition[4];
	alignas(16) float32 aFraction[4];
	v128::Store_i32(Position, aPosition);
	v128::Store(v128::Sub(Coords, v128::Cast_f32(Position)), aFraction);

	// Tetrahedral interpolation visits vertices in descending fractional coordinate order
	int aAxes[] = { 0, 1, 2 };
	if (aFraction[aAxes[0]] < aFraction[aAxes[1]])
		FSwap(aAxes[0], aAxes[1]);
	if (aFraction[aAxes[1]] < aFraction[aAxes[2]])
		FSwap(aAxes[1], aAxes[2]);
	if (aFraction[aAxes[0]] < aFraction[aAxes[1]])
		FSwap(aAxes[0], aAxes[1]);

	int iColor = (aPosition[2] * m_Size + aPosition[1]) * m_Size + aPosition[0];
	float32 Previous = 1.0f;
	v128 Result = v128::Zero();

	for (int Axis : aAxes)
	{
		const v128 Weight = v128::Scalar(Previous - aFraction[Axis]);
		Result = v128::MulAdd(vec4::ToV128(m_Colors[iColor]), Weight, Result);
		Previous = aFraction[Axis];
		if (aPosition[Axis] < Last)
			iColor += aStrides[Axis];
	}

	return v128::MulAdd(vec4::ToV128(m_Colors[iColor]), v128::Scalar(Previous), Result);
}
