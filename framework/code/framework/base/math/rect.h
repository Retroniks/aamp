// ----------------------------------------------------------------
// File: rect.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/math/vec2.h>

// Vertical alignment
enum FRectVerticalAlign
{
	F_RECT_VALIGN_ABOVE,
	F_RECT_VALIGN_TOP,
	F_RECT_VALIGN_CENTER,
	F_RECT_VALIGN_BOTTOM,
	F_RECT_VALIGN_BELOW,
	F_RECT_VALIGN_NONE,
};

// Horizontal alignment
enum FRectHorizontalAlign
{
	F_RECT_HALIGN_LEFT_OF,
	F_RECT_HALIGN_LEFT,
	F_RECT_HALIGN_CENTER,
	F_RECT_HALIGN_RIGHT,
	F_RECT_HALIGN_RIGHT_OF,
	F_RECT_HALIGN_NONE,
};

// ----------------------------------------------------------------
// Class:		FRect
// Description:	Rectangle
// ----------------------------------------------------------------
template <typename T>
class FRect
{
	typedef FVector2<T> LVec2;

public:
	FRect() { Invalidate(); }
	FRect(T Left, T Top, T Right, T Bottom) : m_Left(Left), m_Top(Top), m_Right(Right), m_Bottom(Bottom) { }

	// Construct rect from min and max positions
	static FRect<T> PositionConstruct(const LVec2& Min, const LVec2& Max) { return FRect<T>(Min.x, Min.y, Max.x, Max.y); }
	// Construct rect from min and max positions
	static FRect<T> PositionConstruct(T Left, T Top, T Right, T Bottom) { return FRect<T>(Left, Top, Right, Bottom); }
	// Construct rect from a size
	static FRect<T> SizeConstruct(const LVec2& Size) { return FRect<T>(0, 0, Size.x, Size.y); }
	// Construct rect from a size
	static FRect<T> SizeConstruct(T SizeX, T SizeY) { return FRect<T>(0, 0, SizeX, SizeY); }
	// Construct rect from position and size
	static FRect<T> SizeConstruct(const LVec2& Position, const LVec2& Size) { return FRect<T>(Position.x, Position.y, Position.x + Size.x, Position.y + Size.y); }
	// Construct rect from position and size
	static FRect<T> SizeConstruct(T PositionX, T PositionY, T SizeX, T SizeY) { return FRect<T>(PositionX, PositionY, PositionX + SizeX, PositionY + SizeY); }

	// Make the rect invalid by settings min and max to inf and -inf respectively
	void Invalidate();
	// Modifies this to be the union of itself and the specified rect
	void Union(const FRect<T>& Rect);
	// Modifies this to be the intersection of itself and the specified rect
	void Intersect(const FRect<T>& Rect);
	// Returns true if this rect overlaps the specified rect
	bool Overlaps(const FRect<T>& Rect) const;
	// Returns true if this rect overlaps the specified point
	bool Overlaps(const LVec2& Point) const;
	// Positions this rectangle in relation to the layout rectangle
	void Align(const FRect<T>& LayoutRect, FRectHorizontalAlign, FRectVerticalAlign, T HorizontalOffset = 0, T VerticalOffset = 0);
	// Uniformly move all edges by the specified offset
	void Resize(T Delta) { m_Left -= Delta; m_Top -= Delta; m_Right += Delta; m_Bottom += Delta; }
	// Non-uniformly move all edges by the specified offset
	void Resize(const LVec2& Delta) { m_Left -= Delta.x; m_Top -= Delta.y; m_Right += Delta.x; m_Bottom += Delta.y; }
	// Translate rectangle
	void Translate(T DeltaX, T DeltaY) { m_Left += DeltaX; m_Top += DeltaY; m_Right += DeltaX; m_Bottom += DeltaY; }
	// Translate rectangle
	void Translate(const LVec2& Delta) { m_Left += Delta.x; m_Top += Delta.y; m_Right += Delta.x; m_Bottom += Delta.y; }
	// Move top edge by the specified offset
	void TranslateTop(T Delta) { m_Top = FMin<decltype(m_Top + Delta)>(m_Top + Delta, m_Bottom); }
	// Move left edge by the specified offset
	void TranslateLeft(T Delta) { m_Left = FMin<decltype(m_Left + Delta)>(m_Left + Delta, m_Right); }
	// Move right edge by the specified offset
	void TranslateRight(T Delta) { m_Right = FMax<decltype(m_Right + Delta)>(m_Right + Delta, m_Left); }
	// Move bottom edge by the specified offset
	void TranslateBottom(T Delta) { m_Bottom = FMax<decltype(m_Bottom + Delta)>(m_Bottom + Delta, m_Top); }
	// Set top edge
	void SetTop(T s) { m_Top = s; }
	// Set left edge
	void SetLeft(T s) { m_Left = s; }
	// Set right edge
	void SetRight(T s) { m_Right = s; }
	// Set bottom edge
	void SetBottom(T s) { m_Bottom = s; }
	// Set width, extending to right
	void SetWidth(T w) { m_Right = m_Left + w; }
	// Set height, extending down
	void SetHeight(T h) { m_Bottom = m_Top + h; }
	// Get top edge
	T GetTop() const { return m_Top; }
	// Get left edge
	T GetLeft() const { return m_Left; }
	// Get right edge
	T GetRight() const { return m_Right; }
	// Get bottom edge
	T GetBottom() const { return m_Bottom; }
	// Get width
	T GetWidth() const { return m_Right > m_Left ? m_Right - m_Left : 0; }
	// Get height
	T GetHeight() const { return m_Bottom > m_Top ? m_Bottom - m_Top: 0; }
	// Get dimensions as a 2D vector
	LVec2 GetDimensions() const { return LVec2(GetWidth(), GetHeight()); }
	// Get min coordinates
	LVec2 GetTopLeftPosition() const { return LVec2(m_Left, m_Top); }
	// Get max coordinates
	LVec2 GetBottomRightPosition() const { return LVec2(m_Right, m_Bottom); }
	// Returns resized rectangle
	FRect<T> GetResized(T DeltaX, T DeltaY) const { auto Temp = *this; Temp.Resize(LVec2(DeltaX, DeltaY)); return Temp; }
	// Returns resized rectangle
	FRect<T> GetResized(const LVec2& Delta) const { auto Temp = *this; Temp.Resize(Delta); return Temp; }
	// Returns translated rectangle
	FRect<T> GetTranslated(T DeltaX, T DeltaY) const { auto Temp = *this; Temp.Translate(DeltaX, DeltaY); return Temp; }
	// Returns translated rectangle
	FRect<T> GetTranslated(const LVec2& Delta) const { auto Temp = *this; Temp.Translate(Delta); return Temp; }

	// Returns true if the rectangle area is positive
	bool IsValid() const { return m_Right > m_Left && m_Bottom > m_Top; }

	// Returns true if the rects are equal
	bool operator == (const FRect<T>& Rect) const { return m_Top == Rect.m_Top && m_Left == Rect.m_Left && m_Right == Rect.m_Right && m_Bottom == Rect.m_Bottom; }
	// Returns true if the rects are not equal
	bool operator != (const FRect<T>& Rect) const { return !(*this == Rect); }

private:
	T m_Left;
	T m_Top;
	T m_Right;
	T m_Bottom;
};

// ----------------------------------------------------------------
// Function:	Invalidate
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FRect<T>::Invalidate()
{
	m_Top = FNumericLimits<T>::GetMax();
	m_Left = FNumericLimits<T>::GetMax();
	m_Right = FNumericLimits<T>::GetMin();
	m_Bottom = FNumericLimits<T>::GetMin();
}

// ----------------------------------------------------------------
// Function:	Union
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FRect<T>::Union(const FRect<T>& Rect)
{
	m_Left = FMin(m_Left, Rect.m_Left);
	m_Top = FMin(m_Top, Rect.m_Top);
	m_Right = FMax(m_Right, Rect.m_Right);
	m_Bottom = FMax(m_Bottom, Rect.m_Bottom);
}

// ----------------------------------------------------------------
// Function:	Intersect
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FRect<T>::Intersect(const FRect<T>& Rect)
{
	m_Left = FMax(m_Left, Rect.m_Left);
	m_Top = FMax(m_Top, Rect.m_Top);
	m_Right = FMin(m_Right, Rect.m_Right);
	m_Bottom = FMin(m_Bottom, Rect.m_Bottom);

	m_Right = FMax(m_Left, m_Right);
	m_Bottom = FMax(m_Top, m_Bottom);
}

// ----------------------------------------------------------------
// Function:	Overlaps
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FRect<T>::Overlaps(const FRect<T>& Rect) const
{
	return m_Right > Rect.m_Left && m_Left < Rect.m_Right &&
		m_Bottom > Rect.m_Top && m_Top < Rect.m_Bottom;
}

// ----------------------------------------------------------------
// Function:	Overlaps
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FRect<T>::Overlaps(const LVec2& Point) const
{
	return Point.x >= m_Left && Point.x < m_Right &&
		Point.y >= m_Top && Point.y < m_Bottom;
}

// ----------------------------------------------------------------
// Function:	Align
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FRect<T>::Align(const FRect<T>& LayoutRect, FRectHorizontalAlign HAlign, FRectVerticalAlign VAlign, T HorizontalOffset, T VerticalOffset)
{
	T OffsetH = HorizontalOffset + LayoutRect.m_Left - m_Left;
	T OffsetV = VerticalOffset + LayoutRect.m_Top - m_Top;

	// Align horizontally
	switch (HAlign)
	{
	case F_RECT_HALIGN_LEFT_OF: OffsetH -= GetWidth(); break;
	case F_RECT_HALIGN_RIGHT_OF: OffsetH += LayoutRect.GetWidth(); break;
	case F_RECT_HALIGN_RIGHT: OffsetH += LayoutRect.GetWidth() - GetWidth(); break;
	case F_RECT_HALIGN_CENTER: OffsetH += (LayoutRect.GetWidth() - GetWidth()) / 2; break;
	case F_RECT_HALIGN_NONE: OffsetH = HorizontalOffset; break;
	default: break;
	}

	// Align vertically
	switch (VAlign)
	{
	case F_RECT_VALIGN_ABOVE: OffsetV -= GetHeight(); break;
	case F_RECT_VALIGN_BELOW: OffsetV += LayoutRect.GetHeight(); break;
	case F_RECT_VALIGN_BOTTOM: OffsetV += LayoutRect.GetHeight() - GetHeight(); break;
	case F_RECT_VALIGN_CENTER: OffsetV += (LayoutRect.GetHeight() - GetHeight()) / 2; break;
	case F_RECT_VALIGN_NONE: OffsetV = VerticalOffset; break;
	default: break;
	}

	m_Top += OffsetV;
	m_Left += OffsetH;
	m_Right += OffsetH;
	m_Bottom += OffsetV;
}

// Type definitions
typedef FRect<float32> FRectfloat32;
typedef FRect<int16> FRectInt16;
typedef FRect<int32> FRectInt32;
