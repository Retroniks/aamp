// ----------------------------------------------------------------
// File: hashmap.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hash.h>
#include <framework/base/math/math.h>
#include <framework/base/container/string.h>

class FReader;
class FWriter;

// ----------------------------------------------------------------
// Struct:		FHashTraits
// Description:	Default hash trait for types
// ----------------------------------------------------------------
template <typename TKey>
struct FHashTraits
{
	static F_INLINE uint32 Hash(const TKey& Key) { return FHash32(&Key, sizeof(TKey)); }
	static F_INLINE bool IsEqual(const TKey& A, const TKey& B) { return A == B; }
};

// ----------------------------------------------------------------
// Struct:		FHashTraits<FString>
// Description:	Specialization for FString
// ----------------------------------------------------------------
class FString;
template <>
struct FHashTraits<FString>
{
	static uint32 Hash(const FString& Key) { return FHash32(Key); }
	static bool IsEqual(const FString& A, const FString& B) { return A == B; }
};

// ----------------------------------------------------------------
// Class:		FHashBucket
// Description:	Single bucket in hash map (for collision handling)
// ----------------------------------------------------------------
template <typename TKey, typename TValue>
struct FHashBucket
{
	enum class LState : uint32
	{
		Empty,
		Occupied,
		Tombstone
	};

	F_INLINE FHashBucket() : m_Hash(0), m_State(LState::Empty) { }
	F_INLINE FHashBucket(uint32 Hash, const TKey& Key, const TValue& Value)
		: m_Hash(Hash), m_State(LState::Occupied), m_Key(Key), m_Value(Value) { }
	F_INLINE FHashBucket(const FHashBucket& Other)
		: m_Hash(Other.m_Hash)
		, m_State(Other.m_State)
		, m_Key(Other.m_Key)
		, m_Value(Other.m_Value) { }
	F_INLINE FHashBucket(FHashBucket&& Other) noexcept
		: m_Hash(Other.m_Hash)
		, m_State(Other.m_State)
		, m_Key(FMove(Other.m_Key))
		, m_Value(FMove(Other.m_Value)) { }
	F_INLINE ~FHashBucket() = default;

	// Copy assignment
	F_INLINE void operator = (const FHashBucket& Other)
	{
		m_Hash = Other.m_Hash;
		m_State = Other.m_State;
		m_Key = Other.m_Key;
		m_Value = Other.m_Value;
	}

	// Move assignment
	F_INLINE void operator = (FHashBucket&& Other) noexcept
	{
		m_Hash = Other.m_Hash;
		m_State = Other.m_State;
		m_Key = FMove(Other.m_Key);
		m_Value = FMove(Other.m_Value);
	}

	// Helper methods to check bucket state
	F_INLINE bool IsEmpty() const { return m_State == LState::Empty; }
	F_INLINE bool IsOccupied() const { return m_State == LState::Occupied; }
	F_INLINE bool IsTombstone() const { return m_State == LState::Tombstone; }

	uint32 m_Hash;
	LState m_State;
	TKey m_Key;
	TValue m_Value;
};

// ----------------------------------------------------------------
// Class:		FHashMap
// Description:	Unordered map container using open addressing and linear probing.
//				Elements are not kept in any particular order.
//				O(1) average insert/remove/lookup, O(n) worst case
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits = FHashTraits<TKey>>
class FHashMap
{
	using LBucket = FHashBucket<TKey, TValue>;

public:
	using LKeyType = TKey;
	using LValueType = TValue;

	// Iterator
	class LIterator
	{
		friend class FHashMap;

	public:
		LIterator() : m_pBuckets(nullptr), m_iCurrent(0), m_iCapacity(0) { }
		LIterator(LBucket* pBuckets, int iCurrent, int iCapacity)
			: m_pBuckets(pBuckets), m_iCurrent(iCurrent), m_iCapacity(iCapacity)
		{
			AdvanceToValid();
		}

		F_INLINE void operator ++ ()
		{
			F_ASSERT(IsValid());
			++m_iCurrent;
			AdvanceToValid();
		}

		F_INLINE bool operator == (const LIterator& Other) const { return m_pBuckets == Other.m_pBuckets && m_iCurrent == Other.m_iCurrent; }
		F_INLINE bool operator != (const LIterator& Other) const { return !(*this == Other); }
		F_INLINE TValue& operator * () const { F_ASSERT(IsValid()); return m_pBuckets[m_iCurrent].m_Value; }
		F_INLINE TValue* operator -> () const { F_ASSERT(IsValid()); return &m_pBuckets[m_iCurrent].m_Value; }
		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pBuckets[m_iCurrent].m_Key; }
		F_INLINE bool IsValid() const { return m_pBuckets != nullptr && m_iCurrent < m_iCapacity; }

	private:
		F_INLINE void AdvanceToValid()
		{
			while (m_iCurrent < m_iCapacity && !m_pBuckets[m_iCurrent].IsOccupied())
				++m_iCurrent;
		}

		LBucket* m_pBuckets;
		int m_iCurrent;
		int m_iCapacity;
	};

	// Const iterator
	class LConstIterator
	{
		friend class FHashMap;

	public:
		LConstIterator() : m_pBuckets(nullptr), m_iCurrent(0), m_iCapacity(0) { }
		LConstIterator(const LIterator& It): m_pBuckets(It.m_pBuckets), m_iCurrent(It.m_iCurrent), m_iCapacity(It.m_iCapacity) { }
		LConstIterator(const LBucket* pBuckets, int iCurrent, int iCapacity) : m_pBuckets(pBuckets), m_iCurrent(iCurrent), m_iCapacity(iCapacity)
		{
			AdvanceToValid();
		}

		F_INLINE void operator ++ ()
		{
			F_ASSERT(IsValid());
			++m_iCurrent;
			AdvanceToValid();
		}

		F_INLINE bool operator == (const LConstIterator& Other) const { return m_pBuckets == Other.m_pBuckets && m_iCurrent == Other.m_iCurrent; }
		F_INLINE bool operator != (const LConstIterator& Other) const { return !(*this == Other); }
		F_INLINE const TValue& operator * () const { F_ASSERT(IsValid()); return m_pBuckets[m_iCurrent].m_Value; }
		F_INLINE const TValue* operator -> () const { F_ASSERT(IsValid()); return &m_pBuckets[m_iCurrent].m_Value; }
		F_INLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pBuckets[m_iCurrent].m_Key; }
		F_INLINE bool IsValid() const { return m_pBuckets != nullptr && m_iCurrent < m_iCapacity; }

	private:
		F_INLINE void AdvanceToValid()
		{
			while (m_iCurrent < m_iCapacity && !m_pBuckets[m_iCurrent].IsOccupied())
				++m_iCurrent;
		}

		const LBucket* m_pBuckets;
		int m_iCurrent;
		int m_iCapacity;
	};

public:
	// Constructs an empty hash map
	FHashMap() : m_pBuckets(nullptr), m_nCapacity(0), m_nSize(0), m_nTombstones(0) { }

	// Constructs a copy of another hash map
	FHashMap(const FHashMap<TKey, TValue, THashTraits>& Other)
		: m_pBuckets(nullptr)
		, m_nCapacity(0)
		, m_nSize(0)
		, m_nTombstones(0)
	{
		operator = (Other);
	}

	// Constructs from a rvalue reference
	FHashMap(FHashMap<TKey, TValue, THashTraits>&& rOther) noexcept
		: m_pBuckets(rOther.m_pBuckets)
		, m_nCapacity(rOther.m_nCapacity)
		, m_nSize(rOther.m_nSize)
		, m_nTombstones(rOther.m_nTombstones)
	{
		rOther.m_pBuckets = nullptr;
		rOther.m_nCapacity = 0;
		rOther.m_nSize = 0;
		rOther.m_nTombstones = 0;
	}

	// Destructor
	~FHashMap()
	{
		Clear();
		InternalDeallocate();
	}

	// Clear map but do not deallocate memory
	void Clear();
	// Clear map and deallocate memory
	void ClearAndDeallocate();
	// Clear map and delete all values
	void DeleteClear();
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Size);
	// Removes an element by key
	bool Remove(const TKey& Key);
	// Removes an element by iterator
	LIterator Remove(const LIterator& It);
	// Finds an element by key
	LIterator Find(const TKey& Key);
	// Finds an element by key
	LConstIterator Find(const TKey& Key) const;
	// Returns an iterator to the first element
	F_INLINE LIterator GetIterator() { return m_nSize == 0 ? LIterator() : LIterator(m_pBuckets, 0, m_nCapacity); }
	// Returns a const iterator to the first element
	F_INLINE LConstIterator GetIterator() const { return m_nSize == 0 ? LConstIterator() : LConstIterator(m_pBuckets, 0, m_nCapacity); }
	// Returns the number of elements in the map
	F_INLINE int GetNum() const { return m_nSize; }
	// Returns true if map is empty
	F_INLINE bool IsEmpty() const { return m_nSize == 0; }
	// Returns true if the specified key is used
	F_INLINE bool IsKeyUsed(const TKey& Key) const { return Find(Key).IsValid(); }

	// Access operator
	TValue& operator [] (const TKey& Key);
	// Const access operator - asserts if key does not exist
	const TValue& operator [] (const TKey& Key) const;
	// Copies the content of another map structure
	void operator = (const FHashMap<TKey, TValue, THashTraits>& Other);
	// Moves the content from another map structure
	void operator = (FHashMap<TKey, TValue, THashTraits>&& rOther) noexcept;
	// Equality comparison
	bool operator == (const FHashMap<TKey, TValue, THashTraits>&) const;
	// Inequality comparison
	bool operator != (const FHashMap<TKey, TValue, THashTraits>& Other) const { return !(*this == Other); }

	// Deserialize
	template <typename T0, typename T1, typename T2> friend FReader& operator >> (FReader&, FHashMap<T0, T1, T2>&);
	// Serialize
	template <typename T0, typename T1, typename T2> friend FWriter& operator << (FWriter&, const FHashMap<T0, T1, T2>&);

	// Standard begin/end iterators
	F_INLINE LIterator begin() { return m_nSize == 0 ? LIterator() : LIterator(m_pBuckets, 0, m_nCapacity); }
	F_INLINE LIterator end() { return LIterator(m_pBuckets, m_nCapacity, m_nCapacity); }
	F_INLINE LConstIterator begin() const { return m_nSize == 0 ? LConstIterator() : LConstIterator(m_pBuckets, 0, m_nCapacity); }
	F_INLINE LConstIterator end() const { return LConstIterator(m_pBuckets, m_nCapacity, m_nCapacity); }

private:
	int InternalFindBucket(const TKey& Key, uint32 Hash) const;
	int InternalFindOrInsertBucket(const TKey& Key, uint32 Hash);
	void InternalCheckLoadFactor();
	void InternalRehash(int NewCapacity);
	void InternalAllocate(int Capacity);
	void InternalDeallocate();

private:
	LBucket* m_pBuckets;
	int m_nCapacity;
	int m_nSize;
	int m_nTombstones;
};

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::Clear()
{
	if (m_pBuckets)
	{
		for (int i = 0; i < m_nCapacity; i++)
		{
			if (m_pBuckets[i].IsOccupied())
			{
				FDestruct(m_pBuckets[i]);
				FCopyConstruct(m_pBuckets[i], LBucket());
			}
		}
	}

	m_nSize = 0;
	m_nTombstones = 0;
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::ClearAndDeallocate()
{
	Clear();
	InternalDeallocate();
}

// ----------------------------------------------------------------
// Function:	DeleteClear
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::DeleteClear()
{
	if (m_pBuckets)
	{
		for (int i = 0; i < m_nCapacity; i++)
		{
			if (m_pBuckets[i].IsOccupied())
				delete m_pBuckets[i].m_Value;
		}
	}

	Clear();
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::Reserve(int Size)
{
	const int NewCapacity = FMax(16, int(FMath::CeilPowerOfTwo(uint32(Size * 2))));
	if (NewCapacity > m_nCapacity)
		InternalRehash(NewCapacity);
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
bool FHashMap<TKey, TValue, THashTraits>::Remove(const TKey& Key)
{
	if (m_nSize == 0)
		return false;

	const uint32 Hash = THashTraits::Hash(Key);
	const int iIndex = InternalFindBucket(Key, Hash);

	if (iIndex >= 0 && m_pBuckets[iIndex].IsOccupied())
	{
		FDestruct(m_pBuckets[iIndex]);
		FCopyConstruct(m_pBuckets[iIndex], LBucket());
		m_pBuckets[iIndex].m_State = LBucket::LState::Tombstone;
		m_pBuckets[iIndex].m_Hash = Hash;
		--m_nSize;
		++m_nTombstones;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
FHashMap<TKey, TValue, THashTraits>::LIterator FHashMap<TKey, TValue, THashTraits>::Remove(const LIterator& It)
{
	F_ASSERT(It.IsValid());

	if (It.m_pBuckets == m_pBuckets && It.m_iCurrent < m_nCapacity)
	{
		const int iCurrent = It.m_iCurrent;
		const uint32 Hash = m_pBuckets[iCurrent].m_Hash;
		FDestruct(m_pBuckets[iCurrent]);
		FCopyConstruct(m_pBuckets[iCurrent], LBucket());
		m_pBuckets[iCurrent].m_State = LBucket::LState::Tombstone;
		m_pBuckets[iCurrent].m_Hash = Hash;
		--m_nSize;
		++m_nTombstones;

		return LIterator(m_pBuckets, iCurrent, m_nCapacity);
	}

	return LIterator();
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
FHashMap<TKey, TValue, THashTraits>::LIterator FHashMap<TKey, TValue, THashTraits>::Find(const TKey& Key)
{
	if (m_nSize == 0)
		return LIterator();

	const uint32 Hash = THashTraits::Hash(Key);
	const int iIndex = InternalFindBucket(Key, Hash);

	if (iIndex >= 0 && m_pBuckets[iIndex].IsOccupied())
		return LIterator(m_pBuckets, iIndex, m_nCapacity);

	return LIterator();
}

// ----------------------------------------------------------------
// Function:	Find
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
FHashMap<TKey, TValue, THashTraits>::LConstIterator FHashMap<TKey, TValue, THashTraits>::Find(const TKey& Key) const
{
	if (m_nSize == 0)
		return LConstIterator();

	const uint32 Hash = THashTraits::Hash(Key);
	const int iIndex = InternalFindBucket(Key, Hash);

	if (iIndex >= 0 && m_pBuckets[iIndex].IsOccupied())
		return LConstIterator(m_pBuckets, iIndex, m_nCapacity);

	return LConstIterator();
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
TValue& FHashMap<TKey, TValue, THashTraits>::operator [] (const TKey& Key)
{
	InternalCheckLoadFactor();

	const uint32 Hash = THashTraits::Hash(Key);
	const int iIndex = InternalFindOrInsertBucket(Key, Hash);

	if (!m_pBuckets[iIndex].IsOccupied())
	{
		// If we're reusing a tombstone, decrement the tombstone count
		if (m_pBuckets[iIndex].IsTombstone())
			--m_nTombstones;

		m_pBuckets[iIndex] = LBucket(Hash, Key, TValue());
		++m_nSize;
	}

	return m_pBuckets[iIndex].m_Value;
}

// ----------------------------------------------------------------
// Function:	operator []
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
const TValue& FHashMap<TKey, TValue, THashTraits>::operator [] (const TKey& Key) const
{
	F_ASSERT_MSG(m_nSize > 0, "Key not found in hash map");

	const uint32 Hash = THashTraits::Hash(Key);
	const int iIndex = InternalFindBucket(Key, Hash);

	F_ASSERT_MSG(iIndex >= 0 && m_pBuckets[iIndex].IsOccupied(), "Key not found in hash map");
	return m_pBuckets[iIndex].m_Value;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::operator = (const FHashMap<TKey, TValue, THashTraits>& Other)
{
	if (this == &Other)
		return;

	Clear();
	InternalDeallocate();

	if (Other.m_nSize > 0)
	{
		InternalAllocate(Other.m_nCapacity);

		for (int i = 0; i < Other.m_nCapacity; i++)
		{
			if (Other.m_pBuckets[i].IsOccupied())
				m_pBuckets[i] = Other.m_pBuckets[i];
		}

		m_nSize = Other.m_nSize;
		// Don't copy tombstones since we only copied occupied buckets
		m_nTombstones = 0;
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::operator = (FHashMap<TKey, TValue, THashTraits>&& rOther) noexcept
{
	if (this == &rOther)
		return;

	Clear();
	InternalDeallocate();

	m_pBuckets = rOther.m_pBuckets;
	m_nCapacity = rOther.m_nCapacity;
	m_nSize = rOther.m_nSize;
	m_nTombstones = rOther.m_nTombstones;

	rOther.m_pBuckets = nullptr;
	rOther.m_nCapacity = 0;
	rOther.m_nSize = 0;
	rOther.m_nTombstones = 0;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
bool FHashMap<TKey, TValue, THashTraits>::operator == (const FHashMap<TKey, TValue, THashTraits>& Other) const
{
	if (m_nSize != Other.m_nSize)
		return false;

	for (int i = 0; i < m_nCapacity; i++)
	{
		if (m_pBuckets[i].IsOccupied())
		{
			auto It = Other.Find(m_pBuckets[i].m_Key);
			if (!It.IsValid() || !(*It == m_pBuckets[i].m_Value))
				return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	InternalFindBucket
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
int FHashMap<TKey, TValue, THashTraits>::InternalFindBucket(const TKey& Key, uint32 Hash) const
{
	if (m_nCapacity == 0)
		return -1;

	int iIndex = Hash & (m_nCapacity - 1);
	int iStart = iIndex;

	do
	{
		// Only stop at truly empty buckets, not tombstones
		if (m_pBuckets[iIndex].IsEmpty())
			return -1;

		// Check if this is the occupied bucket we're looking for
		if (m_pBuckets[iIndex].IsOccupied() && m_pBuckets[iIndex].m_Hash == Hash && THashTraits::IsEqual(m_pBuckets[iIndex].m_Key, Key))
			return iIndex;

		iIndex = (iIndex + 1) & (m_nCapacity - 1);
	}
	while (iIndex != iStart);

	return -1;
}

// ----------------------------------------------------------------
// Function:	InternalFindOrInsertBucket
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
int FHashMap<TKey, TValue, THashTraits>::InternalFindOrInsertBucket(const TKey& Key, uint32 Hash)
{
	F_ASSERT(m_nCapacity > 0);

	int iIndex = Hash & (m_nCapacity - 1);
	int iFirstTombstone = -1;
	int iStart = iIndex;

	do
	{
		// Track first tombstone for potential reuse
		if (m_pBuckets[iIndex].IsTombstone() && iFirstTombstone < 0)
			iFirstTombstone = iIndex;

		// Stop at truly empty bucket
		if (m_pBuckets[iIndex].IsEmpty())
		{
			// Reuse tombstone if we found one
			if (iFirstTombstone >= 0)
				return iFirstTombstone;

			return iIndex;
		}

		// Check if key already exists
		if (m_pBuckets[iIndex].IsOccupied() && m_pBuckets[iIndex].m_Hash == Hash && THashTraits::IsEqual(m_pBuckets[iIndex].m_Key, Key))
			return iIndex;

		iIndex = (iIndex + 1) & (m_nCapacity - 1);
	}
	while (iIndex != iStart);

	F_ASSERT_MSG(false, "Hash map is full");
	return -1;
}

// ----------------------------------------------------------------
// Function:	InternalCheckLoadFactor
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::InternalCheckLoadFactor()
{
	if (m_nCapacity == 0)
	{
		InternalAllocate(16);
	}
	else
	{
		const int nOccupied = m_nSize + m_nTombstones;
		if (nOccupied * 4 >= m_nCapacity * 3)
			InternalRehash(m_nCapacity * 2);
	}
}

// ----------------------------------------------------------------
// Function:	InternalRehash
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::InternalRehash(int NewCapacity)
{
	LBucket* pOldBuckets = m_pBuckets;
	const int nOldCapacity = m_nCapacity;

	m_pBuckets = nullptr;
	m_nCapacity = 0;

	InternalAllocate(NewCapacity);

	if (pOldBuckets)
	{
		for (int i = 0; i < nOldCapacity; i++)
		{
			if (pOldBuckets[i].IsOccupied())
			{
				const int iNewIndex = InternalFindOrInsertBucket(pOldBuckets[i].m_Key, pOldBuckets[i].m_Hash);
				m_pBuckets[iNewIndex] = FMove(pOldBuckets[i]);
				FDestruct(pOldBuckets[i]);
			}
		}

		delete[] pOldBuckets;
	}

	m_nTombstones = 0;
}

// ----------------------------------------------------------------
// Function:	InternalAllocate
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::InternalAllocate(int Capacity)
{
	F_ASSERT(m_pBuckets == nullptr);
	F_ASSERT(Capacity > 0);

	m_pBuckets = new LBucket[Capacity];
	m_nCapacity = Capacity;
}

// ----------------------------------------------------------------
// Function:	InternalDeallocate
// Description: N/A
// ----------------------------------------------------------------
template <typename TKey, typename TValue, typename THashTraits>
void FHashMap<TKey, TValue, THashTraits>::InternalDeallocate()
{
	if (m_pBuckets)
	{
		delete[] m_pBuckets;
		m_pBuckets = nullptr;
	}

	m_nCapacity = 0;
}
