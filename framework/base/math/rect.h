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
	FRect(const LVec2& Min, const LVec2& Max) : m_Min(Min), m_Max(Max) { }

	void Union(const FRect<T>& Rect);
	void Intersect(const FRect<T>& Rect);

	void SetTop(T s)			{ m_Min.y = s; }
	void SetLeft(T s)			{ m_Min.x = s; }
	void SetRight(T s)			{ m_Max.x = s; }
	void SetBottom(T s)			{ m_Max.y = s; }

	T GetTop() const			{ return m_Min.y; }
	T GetLeft() const			{ return m_Min.x; }
	T GetRight() const			{ return m_Max.x; }
	T GetBottom() const			{ return m_Max.y; }
	T GetWidth() const			{ return m_Max.x - m_Min.x; }
	T GetHeight() const			{ return m_Max.y - m_Min.y; }

	LVec2 GetDimensions() const { return m_Max - m_Min; }
	const LVec2& GetMin() const { return m_Min; }
	const LVec2& GetMax() const { return m_Max; }

	void Enlarge(T Delta)		{ m_Min -= LVec2(Delta); m_Max += LVec2(Delta); }
	void MoveTop(T Delta)		{ m_Min.y = FMin(m_Min.y + Delta, m_Max.y); }
	void MoveLeft(T Delta)		{ m_Min.x = FMin(m_Min.x + Delta, m_Max.x); }
	void MoveRight(T Delta)		{ m_Max.x = FMax(m_Max.x + Delta, m_Min.x); }
	void MoveBottom(T Delta)	{ m_Max.y = FMax(m_Max.y + Delta, m_Min.y); }

	FRect<int> operator + (const LVec2& Offset) const { return FRect<T>(m_Min + Offset, m_Max + Offset); }
	FRect<int> operator - (const LVec2& Offset) const { return FRect<T>(m_Min - Offset, m_Max - Offset); }

	void operator += (const LVec2& Pos) { m_Min += Pos; m_Max += Pos; }
	bool operator == (const FRect<T>& Rect) const { return m_Min == Rect.m_Min && m_Max == Rect.m_Max; }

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
