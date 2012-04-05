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

	T GetWidth() const { return m_Max.x - m_Min.x; }
	T GetHeight() const { return m_Max.y - m_Min.y; }
	LVec2 GetDimensions() const { return m_Max - m_Min; }
	const LVec2& GetMin() const { return m_Min; }
	const LVec2& GetMax() const { return m_Max; }

	void AdjustUniformly(T Delta) { m_Min -= LVec2(Delta); m_Max += LVec2(Delta); }

	void AdjustLeft(T Delta)	{ m_Min.x = FMin(m_Min.x + Delta, m_Max.x); }
	void AdjustRight(T Delta)	{ m_Max.x = FMax(m_Max.x + Delta, m_Min.x); }
	void AdjustTop(T Delta)		{ m_Min.y = FMin(m_Min.y + Delta, m_Max.y); }
	void AdjustBottom(T Delta)	{ m_Max.y = FMax(m_Max.y + Delta, m_Min.y); }

	FRect<int> operator + (const LVec2& Offset) const { return FRect<T>(m_Min + Offset, m_Max + Offset); }
	FRect<int> operator - (const LVec2& Offset) const { return FRect<T>(m_Min - Offset, m_Max - Offset); }

	void operator += (const LVec2& Pos) { m_Min += Pos; m_Max += Pos; }
	bool operator == (const FRect<T>& Rect) const { return m_Min == Rect.m_Min && m_Max == Rect.m_Max; }

	LVec2 m_Min;
	LVec2 m_Max;
};
