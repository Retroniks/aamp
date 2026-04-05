// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/serialize.h>
#include "array.h"
#include "list.h"
#include "flatmap.h"
#include "treemap.h"
#include "hashmap.h"

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	Array serialization
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FReader& operator >> (FReader& s, FArray<T, TMemAlignment>& v)
{
	uint32 Length;
	s >> Length;
	v.SetNum(Length);

	for (uint32 i = 0; i < Length; i++)
		s >> v[i];

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	Array serialization
// ----------------------------------------------------------------
template <typename T, uint TMemAlignment>
FWriter& operator << (FWriter& s, const FArray<T, TMemAlignment>& v)
{
	const uint32 Length = v.GetNum();
	s << Length;

	for (uint32 i = 0; i < Length; i++)
		s << v[i];

	return s;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	List deserialization
// ----------------------------------------------------------------
template <typename T>
FReader& operator >> (FReader& s, FList<T>& v)
{
	uint32 Length;
	s >> Length;
	v.Clear();

	for (uint32 i = 0; i < Length; i++)
	{
		T Value;
		s >> Value;
		v.PushBack(FMove(Value));
	}

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	List serialization
// ----------------------------------------------------------------
template <typename T>
FWriter& operator << (FWriter& s, const FList<T>& v)
{
	const uint32 Length = v.GetLength();
	s << Length;

	for (auto It = v.GetBegin(); It != v.GetEnd(); ++It)
		s << *It;

	return s;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	FlatMap deserialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FReader& operator >> (FReader& s, FFlatMap<T0, T1>& v)
{
	uint32 Length;
	s >> Length;
	v.Clear();
	v.Reserve(Length);

	for (uint32 i = 0; i < Length; i++)
	{
		T0 Key;
		T1 Value;
		s >> Key >> Value;
		v[Key] = FMove(Value);
	}

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	FlatMap serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FWriter& operator << (FWriter& s, const FFlatMap<T0, T1>& v)
{
	const uint32 Length = v.GetNum();
	s << Length;

	for (auto It = v.GetIterator(); It.IsValid(); ++It)
		s << It.GetKey() << *It;

	return s;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	TreeMap deserialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FReader& operator >> (FReader& s, FTreeMap<T0, T1>& v)
{
	uint32 Length;
	s >> Length;
	v.Clear();

	for (uint32 i = 0; i < Length; i++)
	{
		T0 Key;
		T1 Value;
		s >> Key >> Value;
		v[Key] = FMove(Value);
	}

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	TreeMap serialization
// ----------------------------------------------------------------
template <typename T0, typename T1>
FWriter& operator << (FWriter& s, const FTreeMap<T0, T1>& v)
{
	const uint32 Length = v.GetNum();
	s << Length;

	for (auto It = v.GetIterator(); It.IsValid(); ++It)
		s << It.GetKey() << *It;

	return s;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	HashMap deserialization
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2>
FReader& operator >> (FReader& s, FHashMap<T0, T1, T2>& v)
{
	uint32 Length;
	s >> Length;
	v.Clear();
	v.Reserve(Length);

	for (uint32 i = 0; i < Length; i++)
	{
		T0 Key;
		T1 Value;
		s >> Key >> Value;
		v[Key] = FMove(Value);
	}

	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	HashMap serialization
// ----------------------------------------------------------------
template <typename T0, typename T1, typename T2>
FWriter& operator << (FWriter& s, const FHashMap<T0, T1, T2>& v)
{
	const uint32 Length = v.GetNum();
	s << Length;

	for (auto It = v.GetIterator(); It.IsValid(); ++It)
		s << It.GetKey() << *It;

	return s;
}
