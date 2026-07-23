// ----------------------------------------------------------------
// File: margin.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include "rect.h"

// ----------------------------------------------------------------
// Class:		FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
class FMargin
{
public:
	enum LUnit
	{
		UNIT_POINT,		// "25pt"
		UNIT_PERCENT,	// "25%"
	};

	// Constructs a zero-size margin
	FMargin();
	// Constructs a margin with uniform space on all sides
	FMargin(T Uniform);
	// Constructs a margin with horizontal and vertical space
	FMargin(T Horizontal, T Vertical);
	// Constructs a margin with individual spacing
	FMargin(T Left, T Top, T Right, T Bottom);
	// Constructs a margin with individual spacing and units
	FMargin(T Left, LUnit LeftUnit, T Top, LUnit TopUnit, T Right, LUnit RightUnit, T Bottom, LUnit BottomUnit);
	// Constructs a margin from a comma separated string
	FMargin(const FString& String);

	// Returns the left margin value, asserts that the unit is UNIT_POINT
	constexpr T GetLeft() const { F_ASSERT(m_LeftUnit == UNIT_POINT); return m_Left; }
	// Returns the top margin value, asserts that the unit is UNIT_POINT
	constexpr T GetTop() const { F_ASSERT(m_TopUnit == UNIT_POINT); return m_Top; }
	// Returns the right margin value, asserts that the unit is UNIT_POINT
	constexpr T GetRight() const { F_ASSERT(m_RightUnit == UNIT_POINT); return m_Right; }
	// Returns the bottom margin value, asserts that the unit is UNIT_POINT
	constexpr T GetBottom() const { F_ASSERT(m_BottomUnit == UNIT_POINT); return m_Bottom; }
	// Returns the left margin value
	constexpr T GetLeftValue() const { return m_Left; }
	// Returns the top margin value
	constexpr T GetTopValue() const { return m_Top; }
	// Returns the right margin value
	constexpr T GetRightValue() const { return m_Right; }
	// Returns the bottom margin value
	constexpr T GetBottomValue() const { return m_Bottom; }
	// Returns the left margin unit
	constexpr LUnit GetLeftUnit() const { return m_LeftUnit; }
	// Returns the top margin unit
	constexpr LUnit GetTopUnit() const { return m_TopUnit; }
	// Returns the right margin unit
	constexpr LUnit GetRightUnit() const { return m_RightUnit; }
	// Returns the bottom margin unit
	constexpr LUnit GetBottomUnit() const { return m_BottomUnit; }

	template <typename U> friend FRect<U> operator - (const FRect<U>& Rect, const FMargin<U>& Margin);
	template <typename U> friend FRect<U> operator + (const FRect<U>& Rect, const FMargin<U>& Margin);
	template <typename U> friend FVector2<U> operator - (const FVector2<U>& Size, const FMargin<U>& Margin);
	template <typename U> friend FVector2<U> operator + (const FVector2<U>& Size, const FMargin<U>& Margin);
	template <typename U> friend FMargin<U> FMin(const FMargin<U>&, const FMargin<U>&);
	template <typename U> friend FMargin<U> FMax(const FMargin<U>&, const FMargin<U>&);

private:
	T m_Left;
	T m_Top;
	T m_Right;
	T m_Bottom;

	LUnit m_LeftUnit;
	LUnit m_TopUnit;
	LUnit m_RightUnit;
	LUnit m_BottomUnit;
};

// ----------------------------------------------------------------
// Function:	FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T>::FMargin() :
	m_Left(0), m_Top(0), m_Right(0), m_Bottom(0),
	m_LeftUnit(UNIT_POINT), m_TopUnit(UNIT_POINT), m_RightUnit(UNIT_POINT), m_BottomUnit(UNIT_POINT)
{
}

// ----------------------------------------------------------------
// Function:	FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T>::FMargin(T Uniform) :
	m_Left(Uniform), m_Top(Uniform), m_Right(Uniform), m_Bottom(Uniform),
	m_LeftUnit(UNIT_POINT), m_TopUnit(UNIT_POINT), m_RightUnit(UNIT_POINT), m_BottomUnit(UNIT_POINT)
{
}

// ----------------------------------------------------------------
// Function:	FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T>::FMargin(T Horizontal, T Vertical) :
	m_Left(Horizontal), m_Top(Vertical), m_Right(Horizontal), m_Bottom(Vertical),
	m_LeftUnit(UNIT_POINT), m_TopUnit(UNIT_POINT), m_RightUnit(UNIT_POINT), m_BottomUnit(UNIT_POINT)
{
}

// ----------------------------------------------------------------
// Function:	FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T>::FMargin(T Left, T Top, T Right, T Bottom) :
	m_Left(Left), m_Top(Top), m_Right(Right), m_Bottom(Bottom),
	m_LeftUnit(UNIT_POINT), m_TopUnit(UNIT_POINT), m_RightUnit(UNIT_POINT), m_BottomUnit(UNIT_POINT)
{
}

// ----------------------------------------------------------------
// Function:	FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T>::FMargin(T Left, LUnit LeftUnit, T Top, LUnit TopUnit, T Right, LUnit RightUnit, T Bottom, LUnit BottomUnit) :
	m_Left(Left), m_Top(Top), m_Right(Right), m_Bottom(Bottom),
	m_LeftUnit(LeftUnit), m_TopUnit(TopUnit), m_RightUnit(RightUnit), m_BottomUnit(BottomUnit)
{
}

// ----------------------------------------------------------------
// Function:	FMargin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T>::FMargin(const FString& String)
{
	struct
	{
		T m_nUnits;
		LUnit m_Unit;
	} Values[4];

	int nValues = 0;
	int iPosition = 0;
	FString Substring;

	while (String.GetSubstringBySeparator(iPosition, ',', Substring))
	{
		Values[nValues].m_Unit = UNIT_POINT;

		const int Length = Substring.GetLength();
		if (Length > 1 && !FStringTools::IsNumeric(Substring[Length - 1]) && Substring[Length - 1] != '.')
		{
			const char* pSubstring = Substring.GetPtr();

			// X%
			if (pSubstring[Length-1] == '%')
			{
				Values[nValues].m_Unit = UNIT_PERCENT;
				Substring.PopBack();
			}
			// Xpt
			else if (Length > 2 && !FStringTools::Compare(pSubstring + Length - 2, "pt", 2))
			{
				Values[nValues].m_Unit = UNIT_POINT;
				Substring.PopBack(2);
			}
			else
				F_ASSERT(false);
		}

		Values[nValues++].m_nUnits = Substring.ParseInt32();
	}

	if (nValues == 1)
	{
		m_Left = m_Top = m_Right = m_Bottom = Values[0].m_nUnits;
		m_LeftUnit = m_TopUnit = m_RightUnit = m_BottomUnit = Values[0].m_Unit;
	}
	else if (nValues == 2)
	{
		m_Left = m_Right = Values[0].m_nUnits;
		m_Top = m_Bottom = Values[1].m_nUnits;
		m_LeftUnit = m_RightUnit = Values[0].m_Unit;
		m_TopUnit = m_BottomUnit = Values[1].m_Unit;
	}
	else if (nValues == 4)
	{
		m_Left = Values[0].m_nUnits;
		m_LeftUnit = Values[0].m_Unit;
		m_Top = Values[1].m_nUnits;
		m_TopUnit = Values[1].m_Unit;
		m_Right = Values[2].m_nUnits;
		m_RightUnit = Values[2].m_Unit;
		m_Bottom = Values[3].m_nUnits;
		m_BottomUnit = Values[3].m_Unit;
	}
	else
		F_ASSERT(false);
}

// ----------------------------------------------------------------
// Function:	operator +
// Description:	Adds a margin to a rect resulting in a larger rect
//				and returns the result
// ----------------------------------------------------------------
template <typename T>
FRect<T> operator + (const FRect<T>& Rect, const FMargin<T>& Margin)
{
	FRect<T> NewRect = Rect;

	// Left
	if (Margin.m_LeftUnit == FMargin<T>::UNIT_PERCENT)
		NewRect.TranslateLeft(-Rect.GetWidth() * Margin.m_Left / T(100));
	else
		NewRect.TranslateLeft(-Margin.m_Left);

	// Right
	if (Margin.m_RightUnit == FMargin<T>::UNIT_PERCENT)
		NewRect.TranslateRight(Rect.GetWidth() * Margin.m_Right / T(100));
	else
		NewRect.TranslateRight(Margin.m_Right);

	// Top
	if (Margin.m_TopUnit == FMargin<T>::UNIT_PERCENT)
		NewRect.TranslateTop(-Rect.GetHeight() * Margin.m_Top / T(100));
	else
		NewRect.TranslateTop(-Margin.m_Top);

	// Bottom
	if (Margin.m_BottomUnit == FMargin<T>::UNIT_PERCENT)
		NewRect.TranslateBottom(Rect.GetHeight() * Margin.m_Bottom / T(100));
	else
		NewRect.TranslateBottom(Margin.m_Bottom);

	return NewRect;
}

// ----------------------------------------------------------------
// Function:	operator -
// Description:	Subtracts a margin to a rect resulting in a smaller
//				rect and returns the result
// ----------------------------------------------------------------
template <typename T>
FRect<T> operator - (const FRect<T>& Rect, const FMargin<T>& Margin)
{
	const T Width = Rect.GetWidth();
	const T Height = Rect.GetHeight();

	FRect<T> NewRect = Rect;

	T HorizontalMargin[2] = { 0, 0 };
	HorizontalMargin[Margin.m_LeftUnit] += Margin.m_Left;
	HorizontalMargin[Margin.m_RightUnit] += Margin.m_Right;

	T VerticalMargin[2] = { 0, 0 };
	VerticalMargin[Margin.m_TopUnit] += Margin.m_Top;
	VerticalMargin[Margin.m_BottomUnit] += Margin.m_Bottom;

	// Left
	if (Margin.m_Left)
	{
		if (Margin.m_LeftUnit == FMargin<T>::UNIT_PERCENT)
			NewRect.TranslateLeft((Width - HorizontalMargin[FMargin<T>::UNIT_POINT]) * Margin.m_Left / (T(100) + HorizontalMargin[FMargin<T>::UNIT_PERCENT]));
		else
			NewRect.TranslateLeft(Margin.m_Left);
	}

	// Right
	if (Margin.m_Right)
	{
		if (Margin.m_RightUnit == FMargin<T>::UNIT_PERCENT)
			NewRect.TranslateRight(-(Width - HorizontalMargin[FMargin<T>::UNIT_POINT]) * Margin.m_Right / (T(100) + HorizontalMargin[FMargin<T>::UNIT_PERCENT]));
		else
			NewRect.TranslateRight(-Margin.m_Right);
	}

	// Top
	if (Margin.m_Top)
	{
		if (Margin.m_TopUnit == FMargin<T>::UNIT_PERCENT)
			NewRect.TranslateTop((Height - VerticalMargin[FMargin<T>::UNIT_POINT]) * Margin.m_Top / (T(100) + VerticalMargin[FMargin<T>::UNIT_PERCENT]));
		else
			NewRect.TranslateTop(Margin.m_Top);
	}

	// Bottom
	if (Margin.m_Bottom)
	{
		if (Margin.m_BottomUnit == FMargin<T>::UNIT_PERCENT)
			NewRect.TranslateBottom(-(Height - VerticalMargin[FMargin<T>::UNIT_POINT]) * Margin.m_Bottom / (T(100) + VerticalMargin[FMargin<T>::UNIT_PERCENT]));
		else
			NewRect.TranslateBottom(-Margin.m_Bottom);
	}

	return NewRect;
}

// ----------------------------------------------------------------
// Function:	operator +
// Description:	Adds a margin to a rect resulting in a larger rect
// ----------------------------------------------------------------
template <typename T>
void operator += (FRect<T>& rRect, const FMargin<T>& Margin)
{
	rRect = rRect + Margin;
}

// ----------------------------------------------------------------
// Function:	operator -
// Description:	Subtracts a margin to a rect resulting in a smaller
//				rect
// ----------------------------------------------------------------
template <typename T>
void operator -= (FRect<T>& rRect, const FMargin<T>& Margin)
{
	rRect = rRect - Margin;
}

// ----------------------------------------------------------------
// Function:	operator +
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> operator + (const FVector2<T>& Size, const FMargin<T>& Margin)
{
	FVector2<T> NewSize = Size;

	// Left
	if (Margin.m_LeftUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.x += Size.x * Margin.m_Left / T(100);
	else
		NewSize.x += Margin.m_Left;

	// Right
	if (Margin.m_RightUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.x += Size.x * Margin.m_Right / T(100);
	else
		NewSize.x += Margin.m_Right;

	// Top
	if (Margin.m_TopUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.y += Size.y * Margin.m_Top / T(100);
	else
		NewSize.y += Margin.m_Top;

	// Bottom
	if (Margin.m_BottomUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.y += Size.y * Margin.m_Bottom / T(100);
	else
		NewSize.y += Margin.m_Bottom;

	return NewSize;
}

// ----------------------------------------------------------------
// Function:	operator -
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FVector2<T> operator - (const FVector2<T>& Size, const FMargin<T>& Margin)
{
	FVector2<T> NewSize = Size;

	// Left
	if (Margin.m_LeftUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.x -= Size.x * Margin.m_Left / T(100);
	else
		NewSize.x -= Margin.m_Left;

	// Right
	if (Margin.m_RightUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.x -= Size.x * Margin.m_Right / T(100);
	else
		NewSize.x -= Margin.m_Right;

	// Top
	if (Margin.m_TopUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.y -= Size.y * Margin.m_Top / T(100);
	else
		NewSize.y -= Margin.m_Top;

	// Bottom
	if (Margin.m_BottomUnit == FMargin<T>::UNIT_PERCENT)
		NewSize.y -= Size.y * Margin.m_Bottom / T(100);
	else
		NewSize.y -= Margin.m_Bottom;

	NewSize.x = FMax<T>(NewSize.x, 0);
	NewSize.y = FMax<T>(NewSize.y, 0);

	return NewSize;
}

// ----------------------------------------------------------------
// Function:	operator +=
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void operator += (FVector2<T>& rSize, const FMargin<T>& Margin)
{
	rSize = rSize + Margin;
}

// ----------------------------------------------------------------
// Function:	operator -=
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void operator -= (FVector2<T>& rSize, const FMargin<T>& Margin)
{
	rSize = rSize - Margin;
}

// ----------------------------------------------------------------
// Function:	FMin
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T> FMin(const FMargin<T>& x, const FMargin<T>& y)
{
	return FMargin<T>(
		FMin(x.m_Left, y.m_Left),
		FMin(x.m_Top, y.m_Top),
		FMin(x.m_Right, y.m_Right),
		FMin(x.m_Bottom, y.m_Bottom)
	);
}

// ----------------------------------------------------------------
// Function:	FMax
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FMargin<T> FMax(const FMargin<T>& x, const FMargin<T>& y)
{
	return FMargin<T>(
		FMax(x.m_Left, y.m_Left),
		FMax(x.m_Top, y.m_Top),
		FMax(x.m_Right, y.m_Right),
		FMax(x.m_Bottom, y.m_Bottom)
	);
}
