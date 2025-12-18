// ----------------------------------------------------------------
// File: keyvaluepair.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// ----------------------------------------------------------------
// Class:		FKeyValuePair
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
class FKeyValuePair
{
public:
	FKeyValuePair() = default;
	~FKeyValuePair() = default;

	F_INLINE explicit FKeyValuePair(const TKey& Key) : m_Key(Key) {}
	F_INLINE explicit FKeyValuePair(const TKey& Key, const TValue& Value) : m_Key(Key), m_Value(Value) {}
	F_INLINE FKeyValuePair(const FKeyValuePair& Other) : m_Key(Other.m_Key), m_Value(Other.m_Value) {}
	F_INLINE FKeyValuePair(FKeyValuePair&& rOther) noexcept : m_Key(FMove(rOther.m_Key)), m_Value(FMove(rOther.m_Value)) {}

	F_INLINE void operator = (const FKeyValuePair& Other) { m_Key = Other.m_Key; m_Value = Other.m_Value; }
	F_INLINE void operator = (FKeyValuePair&& rOther) noexcept { m_Key = FMove(rOther.m_Key); m_Value = FMove(rOther.m_Value); }
	F_INLINE bool operator <  (const FKeyValuePair& Other) const { return m_Key < Other.m_Key; }
	F_INLINE bool operator == (const FKeyValuePair& Other) const { return m_Key == Other.m_Key; }
	F_INLINE bool operator != (const FKeyValuePair& Other) const { return m_Key != Other.m_Key; }

	TKey m_Key;
	TValue m_Value;
};

