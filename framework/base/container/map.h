// ----------------------------------------------------------------
// File: map.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "array.h"

class FReader;
class FWriter;

// ----------------------------------------------------------------
// Class:		FKeyValuePair
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
class FKeyValuePair
{
public:
	FKeyValuePair() { }
	FKeyValuePair(const TKey& Key) : m_Key(Key) { }
	FKeyValuePair(const TKey& Key, const TValue& Value) : m_Key(Key), m_Value(Value) { }
	FKeyValuePair(const FKeyValuePair& Other) : m_Key(Other.m_Key), m_Value(Other.m_Value) { }
	FKeyValuePair(FKeyValuePair&& rOther) noexcept : m_Key(FMove(rOther.m_Key)), m_Value(FMove(rOther.m_Value)) { }

	void operator = (const FKeyValuePair& Other) { m_Key = Other.m_Key; m_Value = Other.m_Value; }
	void operator = (FKeyValuePair&& rOther) noexcept { m_Key = FMove(rOther.m_Key); m_Value = FMove(rOther.m_Value); }
	bool operator <  (const FKeyValuePair& Other) const { return m_Key < Other.m_Key; }
	bool operator == (const FKeyValuePair& Other) const { return m_Key == Other.m_Key; }

	TKey m_Key;
	TValue m_Value;
};

// ----------------------------------------------------------------
// Class:		FMap
// Description: Map container
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
class FMap
{
	typedef FKeyValuePair<TKey, TValue> LKeyValuePair;

public:
	typedef TKey LKeyType;
	typedef TValue LValueType;

	// Iterator
	class LIterator
	{
		friend class FMap;

	public:
		LIterator() : m_pCurrent(nullptr), m_pLast(nullptr) { }
		LIterator(LKeyValuePair* pCurrent, const LKeyValuePair* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

		F_INLINE void operator ++ ()
		{
			F_ASSERT(IsValid());
			++m_pCurrent;
		}

		F_INLINE TValue& operator * () const
		{
			F_ASSERT(IsValid());
			return m_pCurrent->m_Value;
		}

		F_INLINE TValue* operator -> () const
		{
			F_ASSERT(IsValid());
			return &m_pCurrent->m_Value;
		}

		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pCurrent->m_Key; }
		F_INLINE bool IsValid() const { return m_pCurrent != nullptr && m_pCurrent <= m_pLast; }
		F_INLINE operator bool () const { return IsValid(); }

	private:
		LKeyValuePair* m_pCurrent;
		const LKeyValuePair* m_pLast;
	};

	// Const iterator
	class LConstIterator
	{
		friend class FMap;

	public:
		LConstIterator() : m_pCurrent(nullptr), m_pLast(nullptr) { }
		LConstIterator(const LIterator& It) : m_pCurrent(It.m_pCurrent), m_pLast(It.m_pLast) { }
		LConstIterator(const LKeyValuePair* pCurrent, const LKeyValuePair* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

		F_INLINE void operator ++ ()
		{
			F_ASSERT(IsValid());
			++m_pCurrent;
		}

		F_INLINE const TValue& operator * () const
		{
			F_ASSERT(IsValid());
			return m_pCurrent->m_Value;
		}

		F_INLINE const TValue* operator -> () const
		{
			F_ASSERT(IsValid());
			return &m_pCurrent->m_Value;
		}

		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pCurrent->m_Key; }
		F_INLINE bool IsValid() const { return m_pCurrent != nullptr && m_pCurrent <= m_pLast; }
		F_INLINE operator bool () const { return IsValid(); }

	private:
		const LKeyValuePair* m_pCurrent;
		const LKeyValuePair* m_pLast;
	};

public:
	// Constructs an empty map
	FMap() { }
	// Constructs a copy of another map
	FMap(const FMap<TKey, TValue>& Other) : m_Array(Other.m_Array) { }
	// Constructs a from a rvalue reference
	FMap(FMap<TKey, TValue>&& rOther) noexcept : m_Array(FMove(rOther.m_Array)) { }

	// ----------------------------------------------------------------
	// Function:	Clear
	// Description: N/A
	// ----------------------------------------------------------------
	void Clear()
	{
		m_Array.Clear();
	}

	// ----------------------------------------------------------------
	// Function:	ClearAndDeallocate
	// Description: N/A
	// ----------------------------------------------------------------
	void ClearAndDeallocate()
	{
		m_Array.ClearAndDeallocate();
	}

	// ----------------------------------------------------------------
	// Function:	DeleteClear
	// Description: N/A
	// ----------------------------------------------------------------
	void DeleteClear()
	{
		for (int i = 0; i < m_Array.GetNum(); i++)
			delete m_Array[i].m_Value;

		m_Array.Clear();
	}

	// ----------------------------------------------------------------
	// Function:	Reserve
	// Description: N/A
	// ----------------------------------------------------------------
	void Reserve(int Size)
	{
		m_Array.Reserve(Size);
	}

	// ----------------------------------------------------------------
	// Function:	GetIterator
	// Description: N/A
	// ----------------------------------------------------------------
	LIterator GetIterator()
	{
		if (m_Array.IsEmpty())
			return LIterator();
		else
			return LIterator(&m_Array.GetFirst(), &m_Array.GetLast());
	}

	// ----------------------------------------------------------------
	// Function:	GetIterator
	// Description: N/A
	// ----------------------------------------------------------------
	LConstIterator GetIterator() const
	{
		if (m_Array.IsEmpty())
			return LConstIterator();
		else
			return LConstIterator(&m_Array.GetFirst(), &m_Array.GetLast());
	}

	// ----------------------------------------------------------------
	// Function:	Find
	// Description: N/A
	// ----------------------------------------------------------------
	LIterator Find(const TKey& Key)
	{
		uint iPosition;
		if (m_Array.BinarySearch(LKeyValuePair(Key), &iPosition))
			return LIterator(&m_Array[iPosition], &m_Array.GetLast());

		return LIterator();
	}

	// ----------------------------------------------------------------
	// Function:	Find
	// Description: N/A
	// ----------------------------------------------------------------
	LConstIterator Find(const TKey& Key) const
	{
		uint iPosition;
		if (m_Array.BinarySearch(LKeyValuePair(Key), &iPosition))
			return LConstIterator(&m_Array[iPosition], &m_Array.GetLast());

		return LConstIterator();
	}

	// ----------------------------------------------------------------
	// Function:	IsKeyUsed
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsKeyUsed(const TKey& Key) const
	{
		uint iPosition;
		return m_Array.BinarySearch(LKeyValuePair(Key), &iPosition);
	}

	// ----------------------------------------------------------------
	// Function:	Remove
	// Description: N/A
	// ----------------------------------------------------------------
	LIterator Remove(const LConstIterator& It)
	{
		F_ASSERT(It.IsValid());

		const auto Index = m_Array.Find(*It.m_pCurrent);
		if (Index.IsValid())
		{
			m_Array.RemoveAt(*Index);

			if (m_Array.IsValidIndex(*Index))
				return LIterator(&m_Array[*Index], &m_Array.GetLast());
		}

		return LIterator();
	}

	// ----------------------------------------------------------------
	// Function:	operator []
	// Description: N/A
	// ----------------------------------------------------------------
	TValue& operator [] (const TKey& Key)
	{
		uint iPosition;
		if (m_Array.BinarySearch(LKeyValuePair(Key), &iPosition))
			return m_Array[iPosition].m_Value;

		return InsertAt(iPosition, LKeyValuePair(Key, TValue()));
	}

	// ----------------------------------------------------------------
	// Function:	operator []
	// Description: N/A
	// ----------------------------------------------------------------
	const TValue& operator [] (const TKey& Key) const
	{
		uint iPosition;
		if (m_Array.BinarySearch(LKeyValuePair(Key), &iPosition))
			return m_Array[iPosition].m_Value;

		static TValue DummyValue;
		return DummyValue;
	}

	// ----------------------------------------------------------------
	// Function:	GetNum
	// Description: N/A
	// ----------------------------------------------------------------
	int GetNum() const
	{
		return m_Array.GetNum();
	}

	// ----------------------------------------------------------------
	// Function:	IsEmpty
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsEmpty() const
	{
		return m_Array.IsEmpty();
	}

	// Copies the content of another map structure
	void operator = (const FMap<TKey, TValue>& Other) { m_Array = Other.m_Array; }
	// Moves the content from another map structure
	void operator = (FMap<TKey, TValue>&& rOther) noexcept { m_Array = FMove(rOther.m_Array); }
	// Equality comparison
	bool operator == (const FMap<TKey, TValue>&) const;
	// Inequality comparison
	bool operator != (const FMap<TKey, TValue>& Other) const { return !(*this == Other); }

	// Deserialize
	template <typename T0, typename T1> friend FReader& operator >> (FReader&, FMap<T0, T1>&);
	// Serialize
	template <typename T0, typename T1> friend FWriter& operator << (FWriter&, const FMap<T0, T1>&);

	// Compatibility with range-based for loops in C++11
	LIterator begin() { return LIterator(&m_Array.GetFirst(), &m_Array.GetLast()); }
	LIterator end() { return LIterator(&m_Array.GetLast() + 1, &m_Array.GetLast()); }
	LConstIterator begin() const { return LConstIterator(&m_Array.GetFirst(), &m_Array.GetLast()); }
	LConstIterator end() const { return LConstIterator(&m_Array.GetLast() + 1, &m_Array.GetLast()); }

private:
	// ----------------------------------------------------------------
	// Function:	InsertAt
	// Description: N/A
	// ----------------------------------------------------------------
	TValue& InsertAt(int Index, const LKeyValuePair& KeyValue)
	{
		m_Array.InsertAt(Index, KeyValue);
		return m_Array[Index].m_Value;
	}

private:
	FArray<LKeyValuePair> m_Array;
};

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
bool FMap<TKey, TValue>::operator == (const FMap<TKey, TValue>& Other) const
{
	if (m_Array.GetNum() != Other.m_Array.GetNum())
		return false;

	for (int i = 0; i < m_Array.GetNum(); i++)
	{
		if (m_Array[i].m_Key != Other.m_Array[i].m_Key || m_Array[i].m_Value != Other.m_Array[i].m_Value)
			return false;
	}

	return true;
}
