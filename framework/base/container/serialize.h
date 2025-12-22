// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/serialize.h>
#include "array.h"
#include "flatmap.h"

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Array serialization
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FReader& operator >> (FReader& s, FArray<T, TMemAlignment>& v)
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
template <typename T, uint TMemAlignment>
FWriter& operator << (FWriter& s, const FArray<T, TMemAlignment>& v)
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
FReader& operator >> (FReader& s, typename FFlatMap<T0, T1>::LKeyValuePair& v)
{
	return s >> v.m_Key >> v.m_Value;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: N/A
// ----------------------------------------------------------------
template <typename T0, typename T1>
FWriter& operator << (FWriter& s, const typename FFlatMap<T0, T1>::LKeyValuePair& v)
{
	return s << v.m_Key << v.m_Value;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description: Map serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FReader& operator >> (FReader& s, FFlatMap<T0, T1>& v)
{
	return s >> v.m_Array;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description: Map serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FWriter& operator << (FWriter& s, const FFlatMap<T0, T1>& v)
{
	return s << v.m_Array;
}
