// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: rect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RECT_H
#define FRAMEWORK_RECT_H

#include "vec2.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TRect
	// Description: Rectangle
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TRect
	{
		typedef TVector2<T> CVec2;

	public:
		TRect() { }
		TRect(T x0, T y0, T x1, T y1) : m_Min(x0, y0), m_Max(x1, y1) { }
		TRect(const CVec2 &Min, const CVec2 &Max) : m_Min(Min), m_Max(Max) { }

		T		GetWidth()	const { return m_Max.x - m_Min.x; }
		T		GetHeight()	const { return m_Max.y - m_Min.y; }
		CVec2	GetSize()	const { return m_Max - m_Min; }

		bool	operator == (const TRect<T> &Rect) const { return m_Min == Rect.m_Min && m_Max == Rect.m_Max; }

   		CVec2	m_Min;
		CVec2	m_Max;
	};
}

#endif
