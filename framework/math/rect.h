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
		TRect(const CVec2 &Min, const CVec2 &Max) : m_Min(Min), m_Max(Max) { }

		T		GetWidth()	const { return m_Max.x - m_Min.x; }
		T		GetHeight()	const { return m_Max.y - m_Min.y; }
		CVec2	GetSize()	const { return m_Max - m_Min; }

		CVec2	m_Min;
		CVec2	m_Max;
	};
}

#endif
