// ----------------------------------------------------------------
// File: flatmap.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "array.h"

class FReader;
class FWriter;

// ----------------------------------------------------------------
// Class:		FFlatMap
// Description:	Ordered map container using a sorted array and binary search.
//				Elements are kept sorted by key.
//				O(log n) lookup, O(n) insert/remove
//				Cache-friendly due to contiguous memory layout
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
class FFlatMap
{
	// ----------------------------------------------------------------
	// Class:		LKeyValuePair
	// Description:	N/A
	// ----------------------------------------------------------------
	class LKeyValuePair
	{
	public:
		LKeyValuePair() = default;
		~LKeyValuePair() = default;

		F_INLINE explicit LKeyValuePair(const TKey& Key) : m_Key(Key) {}
		F_INLINE explicit LKeyValuePair(const TKey& Key, const TValue& Value) : m_Key(Key), m_Value(Value) {}
		F_INLINE LKeyValuePair(const LKeyValuePair& Other) : m_Key(Other.m_Key), m_Value(Other.m_Value) {}
		F_INLINE LKeyValuePair(LKeyValuePair&& rOther) noexcept : m_Key(FMove(rOther.m_Key)), m_Value(FMove(rOther.m_Value)) {}

		F_INLINE void operator = (const LKeyValuePair& Other) { m_Key = Other.m_Key; m_Value = Other.m_Value; }
		F_INLINE void operator = (LKeyValuePair&& rOther) noexcept { m_Key = FMove(rOther.m_Key); m_Value = FMove(rOther.m_Value); }
		F_INLINE bool operator <  (const LKeyValuePair& Other) const { return m_Key < Other.m_Key; }
		F_INLINE bool operator == (const LKeyValuePair& Other) const { return m_Key == Other.m_Key; }
		F_INLINE bool operator != (const LKeyValuePair& Other) const { return m_Key != Other.m_Key; }

		TKey m_Key;
		TValue m_Value;
	};

public:
	using LKeyType = TKey;
	using LValueType = TValue;

	// ----------------------------------------------------------------
	// Class:		LIterator
	// Description:	N/A
	// ----------------------------------------------------------------
	class LIterator
	{
		friend class FFlatMap;

	public:
		LIterator() : m_pCurrent(nullptr), m_pLast(nullptr) { }
		LIterator(LKeyValuePair* pCurrent, const LKeyValuePair* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

		F_INLINE bool IsValid() const { return m_pCurrent != nullptr && m_pCurrent <= m_pLast; }
		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pCurrent->m_Key; }
		F_INLINE void operator ++ () { F_ASSERT(IsValid()); ++m_pCurrent; }
		F_INLINE bool operator == (const LIterator& Other) const { return m_pCurrent == Other.m_pCurrent; }
		F_INLINE bool operator != (const LIterator& Other) const { return m_pCurrent != Other.m_pCurrent; }
		F_INLINE TValue& operator * () const { F_ASSERT(IsValid()); return m_pCurrent->m_Value; }
		F_INLINE TValue* operator -> () const { F_ASSERT(IsValid()); return &m_pCurrent->m_Value; }

	private:
		LKeyValuePair* m_pCurrent;
		const LKeyValuePair* m_pLast;
	};

	// ----------------------------------------------------------------
	// Class:		LConstIterator
	// Description:	N/A
	// ----------------------------------------------------------------
	class LConstIterator
	{
		friend class FFlatMap;

	public:
		LConstIterator() : m_pCurrent(nullptr), m_pLast(nullptr) { }
		LConstIterator(const LIterator& It) : m_pCurrent(It.m_pCurrent), m_pLast(It.m_pLast) { }
		LConstIterator(const LKeyValuePair* pCurrent, const LKeyValuePair* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

		F_INLINE bool IsValid() const { return m_pCurrent != nullptr && m_pCurrent <= m_pLast; }
		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pCurrent->m_Key; }
		F_INLINE void operator ++ () { F_ASSERT(IsValid()); ++m_pCurrent; }
		F_INLINE bool operator == (const LConstIterator& Other) const { return m_pCurrent == Other.m_pCurrent; }
		F_INLINE bool operator != (const LConstIterator& Other) const { return m_pCurrent != Other.m_pCurrent; }
		F_INLINE const TValue& operator * () const { F_ASSERT(IsValid()); return m_pCurrent->m_Value; }
		F_INLINE const TValue* operator -> () const { F_ASSERT(IsValid()); return &m_pCurrent->m_Value; }

	private:
		const LKeyValuePair* m_pCurrent;
		const LKeyValuePair* m_pLast;
	};

public:
	// Constructs an empty map
	FFlatMap() { }
	// Constructs a copy of another map
	FFlatMap(const FFlatMap<TKey, TValue>& Other) : m_Array(Other.m_Array) { }
	// Constructs a from a rvalue reference
	FFlatMap(FFlatMap<TKey, TValue>&& rOther) noexcept : m_Array(FMove(rOther.m_Array)) { }

	// Clear map but do not deallocate memory
	void Clear() { m_Array.Clear(); }
	// Clear map and deallocate memory
	void ClearAndDeallocate() { m_Array.ClearAndDeallocate(); }
	// Clear map and delete all values
	void DeleteClear();
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Size) { m_Array.Reserve(Size); }
	// Inserts a key-value pair or replaces value if key already exists
	void Insert(const TKey& Key, const TValue& Value);
	// Removes an element by key
	bool Remove(const TKey& Key);
	// Removes an element by iterator
	LIterator Remove(const LConstIterator& It);
	// Finds an element by key
	LIterator Find(const TKey& Key);
	// Finds an element by key
	LConstIterator Find(const TKey& Key) const;
	// Returns an iterator to the first element
	F_INLINE LIterator GetIterator() { return m_Array.IsEmpty() ? LIterator() : LIterator(&m_Array.GetFirst(), &m_Array.GetLast()); }
	// Returns a const iterator to the first element
	F_INLINE LConstIterator GetIterator() const { return m_Array.IsEmpty() ? LConstIterator() : LConstIterator(&m_Array.GetFirst(), &m_Array.GetLast()); }
	// Returns the number of elements in the map
	F_INLINE int GetNum() const { return m_Array.GetNum(); }
	// Returns true if map is empty
	F_INLINE bool IsEmpty() const { return m_Array.IsEmpty(); }
	// Returns true if the specified key is used
	F_INLINE bool IsKeyUsed(const TKey& Key) const { return m_Array.BinarySearch(LKeyValuePair(Key), nullptr); }

	// Access operator
	TValue& operator [] (const TKey& Key);
	// Const access operator - asserts if key does not exist
	const TValue& operator [] (const TKey& Key) const;
	// Copies the content of another map structure
	void operator = (const FFlatMap<TKey, TValue>& Other) { m_Array = Other.m_Array; }
	// Moves the content from another map structure
	void operator = (FFlatMap<TKey, TValue>&& rOther) noexcept { m_Array = FMove(rOther.m_Array); }
	// Equality comparison
	bool operator == (const FFlatMap<TKey, TValue>&) const;
	// Inequality comparison
	bool operator != (const FFlatMap<TKey, TValue>& Other) const { return !(*this == Other); }

	// Deserialize
	template <typename T0, typename T1> friend FReader& operator >> (FReader&, FFlatMap<T0, T1>&);
	// Serialize
	template <typename T0, typename T1> friend FWriter& operator << (FWriter&, const FFlatMap<T0, T1>&);

	// Standard begin/end iterators
	F_INLINE LIterator begin() { return m_Array.IsEmpty() ? LIterator() : LIterator(&m_Array.GetFirst(), &m_Array.GetLast()); }
	F_INLINE LIterator end() { return m_Array.IsEmpty() ? LIterator() : LIterator(&m_Array.GetLast() + 1, &m_Array.GetLast()); }
	F_INLINE LConstIterator begin() const { return m_Array.IsEmpty() ? LConstIterator() : LConstIterator(&m_Array.GetFirst(), &m_Array.GetLast()); }
	F_INLINE LConstIterator end() const { return m_Array.IsEmpty() ? LConstIterator() : LConstIterator(&m_Array.GetLast() + 1, &m_Array.GetLast()); }

private:
	FArray<LKeyValuePair> m_Array;
};

// ----------------------------------------------------------------
// Function:	DeleteClear
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FFlatMap<TKey, TValue>::DeleteClear()
{
	for (int i = 0; i < m_Array.GetNum(); i++)
		delete m_Array[i].m_Value;

	m_Array.Clear();
}

// ----------------------------------------------------------------
// Function:	Insert
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
void FFlatMap<TKey, TValue>::Insert(const TKey& Key, const TValue& Value)
{
	uint iIndex;
	if (m_Array.BinarySearch(LKeyValuePair(Key), &iIndex))
		m_Array[iIndex].m_Value = Value;
	else
		m_Array.InsertAt(iIndex, LKeyValuePair(Key, Value));
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
bool FFlatMap<TKey, TValue>::Remove(const TKey& Key)
{
	uint iIndex;
	if (m_Array.BinarySearch(LKeyValuePair(Key), &iIndex))
	{
		m_Array.RemoveAt(iIndex);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FFlatMap<TKey, TValue>::LIterator FFlatMap<TKey, TValue>::Remove(const LConstIterator& It)
{
	F_ASSERT(It.IsValid());

	const int iIndex = int(It.m_pCurrent - m_Array.GetPtr());
	m_Array.RemoveAt(iIndex);

	return m_Array.IsEmpty() ? LIterator() : LIterator(m_Array.GetPtr() + iIndex, &m_Array.GetLast());
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FFlatMap<TKey, TValue>::LIterator FFlatMap<TKey, TValue>::Find(const TKey& Key)
{
	uint iIndex;
	if (m_Array.BinarySearch(LKeyValuePair(Key), &iIndex))
		return LIterator(&m_Array[iIndex], &m_Array.GetLast());

	return LIterator();
}

// ----------------------------------------------------------------
// Function:	Find
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
FFlatMap<TKey, TValue>::LConstIterator FFlatMap<TKey, TValue>::Find(const TKey& Key) const
{
	uint iIndex;
	if (m_Array.BinarySearch(LKeyValuePair(Key), &iIndex))
		return LConstIterator(&m_Array[iIndex], &m_Array.GetLast());

	return LConstIterator();
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
TValue& FFlatMap<TKey, TValue>::operator [] (const TKey& Key)
{
	uint iIndex;
	if (m_Array.BinarySearch(LKeyValuePair(Key), &iIndex))
		return m_Array[iIndex].m_Value;

	m_Array.InsertAt(iIndex, LKeyValuePair(Key, TValue()));
	return m_Array[iIndex].m_Value;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
const TValue& FFlatMap<TKey, TValue>::operator [] (const TKey& Key) const
{
	uint iIndex = 0;
	F_UNUSED const bool bFound = m_Array.BinarySearch(LKeyValuePair(Key), &iIndex);
	F_ASSERT(bFound && "Key not found in map");
	return m_Array[iIndex].m_Value;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
bool FFlatMap<TKey, TValue>::operator == (const FFlatMap<TKey, TValue>& Other) const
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
