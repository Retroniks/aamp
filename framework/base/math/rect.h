// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "vec2.h"

// Vertical alignment
enum FRectVerticalAlign
{
	F_RECT_VALIGN_ABOVE,
	F_RECT_VALIGN_TOP,
	F_RECT_VALIGN_CENTER,
	F_RECT_VALIGN_BOTTOM,
	F_RECT_VALIGN_BELOW,
};

// Horizontal alignment
enum FRectHorizontalAlign
{
	F_RECT_HALIGN_LEFT_OF,
	F_RECT_HALIGN_LEFT,
	F_RECT_HALIGN_CENTER,
	F_RECT_HALIGN_RIGHT,
	F_RECT_HALIGN_RIGHT_OF,
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMargin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
struct FMargin
{
	enum LUnit
	{
		UNIT_POINTS,	// "25pt"
		UNIT_PERCENT,	// "25%"
	};

	struct LEdgeMargin
	{
		LEdgeMargin(LUnit Unit, T nUnits) : m_Unit(Unit), m_nUnits(nUnits) { }

		// Unit type
		LUnit m_Unit : 16;
		// Number of units
		T m_nUnits;
	};

	// Constructs a zero-size margin
	FMargin() : m_Left(0), m_Top(0), m_Right(0), m_Bottom(0) { }
	// Constructs a margin with uniform space on all sides
	FMargin(T Uniform) : m_Left(Uniform), m_Top(Uniform), m_Right(Uniform), m_Bottom(Uniform) { }
	// Constructs a margin with horizontal and vertical space
	FMargin(T Horizontal, T Vertical) :  m_Left(Horizontal), m_Top(Vertical),m_Right(Horizontal), m_Bottom(Vertical) { }
	// Constructs a margin with individual spacing
	FMargin(T Left, T Top, T Right, T Bottom) : m_Left(Left), m_Top(Top), m_Right(Right), m_Bottom(Bottom) { }
	// Constructs a margin from a comma separated string
	FMargin(const FString& String) { }

	// Returns the space of the side margins combined
	FVector2<T> GetSidesCombined() const { return FVector2<T>(m_Left + m_Right, m_Top + m_Bottom); }

	T m_Left;
	T m_Top;
	T m_Right;
	T m_Bottom;

	//LEdgeMargin m_Left;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRect
// Description: Rectangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FRect
{
	typedef FVector2<T> LVec2;

public:
	FRect() { m_Left = m_Top = m_Right = m_Bottom = 0;  }
	FRect(T Left, T Top, T Right, T Bottom) : m_Left(Left), m_Top(Top), m_Right(Right), m_Bottom(Bottom) { }

	// Modifies this to be the union of itself and the specified rect
	void Union(const FRect<T>& Rect);
	// Modifies this to be the intersection of itself and the specified rect 	editor_d.exe!UCanvasImpl::AddQuad(UCanvasImpl::LBatch * pBatch, const FVector2<int> & Min, const FVector2<int> & Max, const FVector2<int> & MinUV, const FVector2<int> & MaxUV, int Z)  Line 209 + 0x14 bytes	C++

	void Intersect(const FRect<T>& Rect);
	// Returns true if this rect overlaps the specified rect
	bool Overlaps(const FRect<T>& Rect) const;
	// Returns true if this rect overlaps the specified point
	bool Overlaps(const LVec2& Point) const;

	// Positions this rectangle in relation to the layout rectangle
	void Align(const FRect<T>& LayoutRect, FRectHorizontalAlign, FRectVerticalAlign, T HorizontalOffset = 0, T VerticalOffset = 0);

	// Set top edge
	void SetTop(T s) { m_Top = s; }
	// Set left edge
	void SetLeft(T s) { m_Left = s; }
	// Set right edge
	void SetRight(T s) { m_Right = s; }
	// Set bottom edge
	void SetBottom(T s) { m_Bottom = s; }

	// Get top edge
	T GetTop() const { return m_Top; }
	// Get left edge
	T GetLeft() const { return m_Left; }
	// Get right edge
	T GetRight() const { return m_Right; }
	// Get bottom edge
	T GetBottom() const { return m_Bottom; }
	// Get width
	T GetWidth() const { return m_Right - m_Left; }
	// Get height
	T GetHeight() const { return m_Bottom - m_Top; }
	// Get dimensions as a 2D vector
	LVec2 GetDimensions() const { return LVec2(m_Right - m_Left, m_Bottom - m_Top); }
	// Get min coordinates
	LVec2 GetTopLeftPosition() const { return LVec2(m_Left, m_Top); }
	// Get max coordinates
	LVec2 GetBottomRightPosition() const { return LVec2(m_Right, m_Bottom); }

	// Uniformly move all edges by the specified offset
	void Enlarge(T Delta) { m_Left -= Delta; m_Top -= Delta; m_Right += Delta; m_Bottom += Delta; }
	// Move top edge by the specified offset
	void MoveTop(T Delta) { m_Top = FMin(m_Top + Delta, m_Bottom); }
	// Move left edge by the specified offset
	void MoveLeft(T Delta) { m_Left = FMin(m_Left + Delta, m_Right); }
	// Move right edge by the specified offset
	void MoveRight(T Delta) { m_Right = FMax(m_Right + Delta, m_Left); }
	// Move bottom edge by the specified offset
	void MoveBottom(T Delta) { m_Bottom = FMax(m_Bottom + Delta, m_Top); }

	// Offset position by the offset vector
	FRect<int> operator + (const LVec2& Offset) const { return FRect<T>::PositionConstruct(m_Left + Offset[0], m_Top + Offset[1], m_Right + Offset[0], m_Bottom + Offset[1]); }
	// Offset position by the offset vector
	FRect<int> operator - (const LVec2& Offset) const { return FRect<T>::PositionConstruct(m_Left - Offset[0], m_Top - Offset[1], m_Right - Offset[0], m_Bottom - Offset[1]); }
	// Adds a margin resulting in a larger rect
	FRect<int> operator + (const FMargin<int>& Margin) const { return FRect<T>::PositionConstruct(m_Left - Margin.m_Left, m_Top - Margin.m_Top, m_Right + Margin.m_Right, m_Bottom + Margin.m_Bottom); }
	// Subtracts a margin resulting in a smaller rect
	FRect<int> operator - (const FMargin<int>& Margin) const { return FRect<T>::PositionConstruct(m_Left + Margin.m_Left, m_Top + Margin.m_Top, m_Right - Margin.m_Right, m_Bottom - Margin.m_Bottom); }
	// Offset position by the offset vector
	void operator += (const LVec2& Offset) { m_Left += Offset[0]; m_Top += Offset[1]; m_Right += Offset[0]; m_Bottom += Offset[1]; }
	// Offset position by the offset vector
	void operator -= (const LVec2& Offset) { m_Left -= Offset[0]; m_Top -= Offset[1]; m_Right -= Offset[0]; m_Bottom -= Offset[1]; }
	// Returns true if the rects are equal
	bool operator == (const FRect<T>& Rect) const { return m_Top == Rect.m_Top && m_Left == Rect.m_Left && m_Right == Rect.m_Right && m_Bottom == Rect.m_Bottom; }
	// Adds a margin resulting in a larger rect
	void operator += (const FMargin<int>& Margin) { m_Left -= Margin.m_Left; m_Top -= Margin.m_Top; m_Right += Margin.m_Right; m_Bottom += Margin.m_Bottom; }
	// Subtracts a margin resulting in a smaller rect
	void operator -= (const FMargin<int>& Margin) { m_Left += Margin.m_Left; m_Top += Margin.m_Top; m_Right -= Margin.m_Right; m_Bottom -= Margin.m_Bottom; }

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

private:
	T m_Left;
	T m_Top;
	T m_Right;
	T m_Bottom;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Union
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FRect<T>::Union(const FRect<T>& Rect)
{
	m_Left = FMin(m_Left, Rect.m_Left);
	m_Top = FMin(m_Top, Rect.m_Top);
	m_Right = FMax(m_Right, Rect.m_Right);
	m_Bottom = FMax(m_Bottom, Rect.m_Bottom);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Intersect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Overlaps
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRect<T>::Overlaps(const FRect<T>& Rect) const
{
	return m_Right > Rect.m_Left && m_Left < Rect.m_Right &&
		m_Bottom > Rect.m_Top && m_Top < Rect.m_Bottom;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Overlaps
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRect<T>::Overlaps(const LVec2& Point) const
{
	return Point.x >= m_Left && Point.x < m_Right &&
		Point.y >= m_Top && Point.y < m_Bottom;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Align
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
	}

	// Align vertically
	switch (VAlign)
	{
	case F_RECT_VALIGN_ABOVE: OffsetV -= GetHeight(); break;
	case F_RECT_VALIGN_BELOW: OffsetV += LayoutRect.GetHeight(); break;
	case F_RECT_VALIGN_BOTTOM: OffsetV += LayoutRect.GetHeight() - GetHeight(); break;
	case F_RECT_VALIGN_CENTER: OffsetV += (LayoutRect.GetHeight() - GetHeight()) / 2; break;
	}

	m_Top += OffsetV;
	m_Left += OffsetH;
	m_Right += OffsetH;
	m_Bottom += OffsetV;
}

// Type definitions
typedef FRect<fp32> FRectFP32;
typedef FRect<int16> FRectInt16;
typedef FRect<int32> FRectInt32;

// Functions
template <typename T> FMargin<T> FMin(const FMargin<T>& x, const FMargin<T>& y)
{
	return FMargin<T>(
		FMin(x.m_Left, y.m_Left),
		FMin(x.m_Top, y.m_Top),
		FMin(x.m_Right, y.m_Right),
		FMin(x.m_Bottom, y.m_Bottom)
	);
}

template <typename T> FMargin<T> FMax(const FMargin<T>& x, const FMargin<T>& y)
{
	return FMargin<T>(
		FMax(x.m_Left, y.m_Left),
		FMax(x.m_Top, y.m_Top),
		FMax(x.m_Right, y.m_Right),
		FMax(x.m_Bottom, y.m_Bottom)
	);
}
