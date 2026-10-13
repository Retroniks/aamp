// ----------------------------------------------------------------
// File: serialize.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "stream.h"

F_INLINE FWriter& operator << (FWriter& s, bool v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, char v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, float32 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, float64 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, int8 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, int16 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, int32 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, int64 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, uint8 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, uint16 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, uint32 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, uint64 v) { s.WriteLE(v); return s; }
F_INLINE FWriter& operator << (FWriter& s, FReader& s2) { s2.ReadTo(s, s2.GetSize() - s2.GetPosition()); return s; }
FWriter& operator << (FWriter& s, const char* v);

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	C array deserialization
// ----------------------------------------------------------------
template <typename T, size_t N>
F_INLINE FReader& operator >> (FReader& s, T (&aValues)[N]) {
	for (size_t i = 0; i < N; ++i) {
		s >> aValues[i];
	}
	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	C array serialization
// ----------------------------------------------------------------
template <typename T, size_t N>
F_INLINE FWriter& operator << (FWriter& s, const T (&aValues)[N]) {
	for (size_t i = 0; i < N; ++i) {
		s << aValues[i];
	}
	return s;
}

// ----------------------------------------------------------------
// Function:	operator >>
// Description:	Enum deserialization
// ----------------------------------------------------------------
template <typename T>
F_INLINE typename std::enable_if<std::is_enum<T>::value, FReader&>::type operator >> (FReader& s, T& rEnum) {
	typename std::underlying_type<T>::type Value;
	s >> Value;
	rEnum = static_cast<T>(Value);
	return s;
}

// ----------------------------------------------------------------
// Function:	operator <<
// Description:	Enum serialization
// ----------------------------------------------------------------
template <typename T>
F_INLINE typename std::enable_if<std::is_enum<T>::value, FWriter&>::type operator << (FWriter& os, T Enum) {
	return os << static_cast<typename std::underlying_type<T>::type>(Enum);
}
