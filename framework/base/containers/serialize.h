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
FInputStream& operator >> (FInputStream& s, FArray<T0, T1>& v)
{
	int Length;
	s >> Length;
	v.SetLength(Length);
	for (int i = 0; i < Length; i++)
		s >> v[i];
	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Array serialization
// ----------------------------------------------------------------
template <typename T0, bool T1>
FOutputStream& operator << (FOutputStream& s, const FArray<T0, T1>& v)
{
	const int Length = v.GetLength();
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
FInputStream& operator >> (FInputStream& s, FKeyValuePair<T0, T1>& v)
{
	return s >> v.m_Key >> v.m_Value;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FOutputStream& operator << (FOutputStream& s, const FKeyValuePair<T0, T1>& v)
{
	return s << v.m_Key << v.m_Value;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Map serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FInputStream& operator >> (FInputStream& s, FMap<T0, T1>& v)
{
	return s >> v.m_Array;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Map serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FOutputStream& operator << (FOutputStream& s, const FMap<T0, T1>& v)
{
	return s << v.m_Array;
}
