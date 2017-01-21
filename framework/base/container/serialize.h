// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/stream/stream.h>
#include "array.h"
#include "map.h"

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Array serialization
// ----------------------------------------------------------------
template <typename T0, bool T1>
FReader& operator >> (FReader& s, FArray<T0, T1>& v)
{
	int Length;
	s >> Length;
	v.SetNum(Length);
	for (int i = 0; i < Length; i++)
		s >> v[i];
	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Array serialization
// ----------------------------------------------------------------
template <typename T0, bool T1>
FWriter& operator << (FWriter& s, const FArray<T0, T1>& v)
{
	const int Length = v.GetNum();
	s << Length;
	for (int i = 0; i < Length; i++)
		s << v[i];
	return s;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FReader& operator >> (FReader& s, FKeyValuePair<T0, T1>& v)
{
	return s >> v.m_Key >> v.m_Value;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FWriter& operator << (FWriter& s, const FKeyValuePair<T0, T1>& v)
{
	return s << v.m_Key << v.m_Value;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Map serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FReader& operator >> (FReader& s, FMap<T0, T1>& v)
{
	return s >> v.m_Array;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Map serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FWriter& operator << (FWriter& s, const FMap<T0, T1>& v)
{
	return s << v.m_Array;
}
