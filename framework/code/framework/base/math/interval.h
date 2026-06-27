// ----------------------------------------------------------------
// File: interval.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FInterval
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
class FInterval
{
public:
	// Construct empty interval
	FInterval() : m_Min(0), m_Max(0) { }
	// Construct interval
	FInterval(T Min, T Max);
	// Returns true if the two intervals overlaps
	bool Overlaps(const FInterval& Other, T Epsilon = 0) const;

	T m_Min;
	T m_Max;
};

// ----------------------------------------------------------------
// Function:	FInterval
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FInterval<T>::FInterval(T Min, T Max) : m_Min(Min), m_Max(Max)
{
	F_ASSERT(Min <= Max);
}

// ----------------------------------------------------------------
// Function:	Overlaps
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
bool FInterval<T>::Overlaps(const FInterval& Other, T Epsilon) const
{
	return m_Min + Epsilon < Other.m_Max && Other.m_Min + Epsilon < m_Max;
}
