// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "vec2.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRect
// Description: Rectangle
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
class FRect
{
	typedef FVector2<T> LVec2;

public:
	FRect() { }
	FRect(T x0, T y0, T x1, T y1) : m_Min(x0, y0), m_Max(x1, y1) { }

	// Modifies this to be the union of itself and the specified rect
	void Union(const FRect<T>& Rect);
	// Modifies this to be the intersection of itself and the specified rect
	void Intersect(const FRect<T>& Rect);
	// Returns true if this rect overlaps the specified rect
	bool Overlaps(const FRect<T>& Rect) const;

	// Set top edge
	void SetTop(T s) { m_Min.y = s; }
	// Set left edge
	void SetLeft(T s) { m_Min.x = s; }
	// Set right edge
	void SetRight(T s) { m_Max.x = s; }
	// Set bottom edge
	void SetBottom(T s) { m_Max.y = s; }

	// Get top edge
	T GetTop() const { return m_Min.y; }
	// Get left edge
	T GetLeft() const { return m_Min.x; }
	// Get right edge
	T GetRight() const { return m_Max.x; }
	// Get bottom edge
	T GetBottom() const { return m_Max.y; }
	// Get width
	T GetWidth() const { return m_Max.x - m_Min.x; }
	// Get height
	T GetHeight() const { return m_Max.y - m_Min.y; }
	// Get dimensions as a 2D vector
	LVec2 GetDimensions() const { return m_Max - m_Min; }
	// Get min coordinates
	const LVec2& GetTopLeftPosition() const { return m_Min; }
	// Get max coordinates
	const LVec2& GetBottomRightPosition() const { return m_Max; }

	// Uniformly move all edges by the specified offset
	void Enlarge(T Delta) { m_Min -= LVec2(Delta); m_Max += LVec2(Delta); }
	// Move top edge by the specified offset
	void MoveTop(T Delta) { m_Min.y = FMin(m_Min.y + Delta, m_Max.y); }
	// Move left edge by the specified offset
	void MoveLeft(T Delta) { m_Min.x = FMin(m_Min.x + Delta, m_Max.x); }
	// Move right edge by the specified offset
	void MoveRight(T Delta) { m_Max.x = FMax(m_Max.x + Delta, m_Min.x); }
	// Move bottom edge by the specified offset
	void MoveBottom(T Delta) { m_Max.y = FMax(m_Max.y + Delta, m_Min.y); }

	// Offset position by the offset vector
	FRect<int> operator + (const LVec2& Offset) const { return FRect<T>::PositionConstruct(m_Min + Offset, m_Max + Offset); }
	// Offset position by the offset vector
	FRect<int> operator - (const LVec2& Offset) const { return FRect<T>::PositionConstruct(m_Min - Offset, m_Max - Offset); }
	// Offset position by the offset vector
	void operator += (const LVec2& Offset) { m_Min += Offset; m_Max += Offset; }
	// Returns true if the rects are equal
	bool operator == (const FRect<T>& Rect) const { return m_Min == Rect.m_Min && m_Max == Rect.m_Max; }

	// Construct rect from min and max positions
	static FRect<T> PositionConstruct(const LVec2& Min, const LVec2& Max) { return FRect<T>(Min.x, Min.y, Max.x, Max.y); }
	// Construct rect from min and max positions
	static FRect<T> PositionConstruct(T MinX, T MinY, T MaxX, T MaxY) { return FRect<T>(MinX, MinY, MaxX, MaxY); }
	// Construct rect from position and size
	static FRect<T> SizeConstruct(const LVec2& Position, const LVec2& Size) { return FRect<T>(Position.x, Position.y, Position.x + Size.x, Position.y + Size.y); }
	// Construct rect from position and size
	static FRect<T> SizeConstruct(T PositionX, T PositionY, T SizeX, T SizeY) { return FRect<T>(PositionX, PositionY, PositionX + SizeX, PositionY + SizeY); }

private:
	LVec2 m_Min;
	LVec2 m_Max;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Union
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FRect<T>::Union(const FRect<T>& Rect)
{
	m_Min.x = FMin(m_Min.x, Rect.m_Min.x);
	m_Min.y = FMin(m_Min.y, Rect.m_Min.y);
	m_Max.x = FMax(m_Max.x, Rect.m_Max.x);
	m_Max.y = FMax(m_Max.y, Rect.m_Max.y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Intersect
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
void FRect<T>::Intersect(const FRect<T>& Rect)
{
	m_Min.x = FMax(m_Min.x, Rect.m_Min.x);
	m_Min.y = FMax(m_Min.y, Rect.m_Min.y);
	m_Max.x = FMin(m_Max.x, Rect.m_Max.x);
	m_Max.y = FMin(m_Max.y, Rect.m_Max.y);

	m_Max.x = FMax(m_Min.x, m_Max.x);
	m_Max.y = FMax(m_Min.y, m_Max.y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Overlaps
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename T>
bool FRect<T>::Overlaps(const FRect<T>& Rect) const
{
	return m_Max[0] > Rect.m_Min[0] && m_Min[0] < Rect.m_Max[0] &&
		m_Max[1] > Rect.m_Min[1] && m_Min[1] < Rect.m_Max[1];
}

// Type definitions
typedef FRect<fp32> FRectFP32;
typedef FRect<int16> FRectInt16;
typedef FRect<int32> FRectInt32;
