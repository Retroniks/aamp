// ----------------------------------------------------------------
// File: hashset.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/hash/hashtraits.h>
#include <framework/base/math/math.h>

// ----------------------------------------------------------------
// Struct:		FHashSetBucket
// Description:	Single bucket in hash set
// ----------------------------------------------------------------
template <typename TKey>
struct FHashSetBucket
{
	enum class LState : uint32
	{
		EMPTY,
		OCCUPIED,
		TOMBSTONE
	};

	F_INLINE FHashSetBucket() : m_Hash(0), m_State(LState::EMPTY), m_Key() { }
	F_INLINE FHashSetBucket(uint32 Hash, const TKey& Key) : m_Hash(Hash), m_State(LState::OCCUPIED), m_Key(Key) { }

	F_INLINE bool IsEmpty() const { return m_State == LState::EMPTY; }
	F_INLINE bool IsOccupied() const { return m_State == LState::OCCUPIED; }
	F_INLINE bool IsTombstone() const { return m_State == LState::TOMBSTONE; }

	uint32 m_Hash;
	LState m_State;
	TKey m_Key;
};

// ----------------------------------------------------------------
// Class:		FHashSet
// Description:	Unordered set container using open addressing and linear probing
//				Elements are not kept in any particular order
//				O(1) average insert/remove/lookup, O(n) worst case
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits = FHashTraits<TKey>>
class FHashSet
{
	using LBucket = FHashSetBucket<TKey>;

public:
	using LKeyType = TKey;

	// Const iterator, keys can not be changed in place
	class LConstIterator
	{
		friend class FHashSet;

	public:
		LConstIterator() : m_pBuckets(nullptr), m_iCurrent(0), m_iCapacity(0) { }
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
		F_INLINE const TKey& operator * () const { F_ASSERT(IsValid()); return m_pBuckets[m_iCurrent].m_Key; }
		F_INLINE const TKey* operator -> () const { F_ASSERT(IsValid()); return &m_pBuckets[m_iCurrent].m_Key; }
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
	// Constructs an empty hash set
	FHashSet() : m_pBuckets(nullptr), m_nCapacity(0), m_nSize(0), m_nTombstones(0) { }

	// Constructs a copy of another hash set
	FHashSet(const FHashSet<TKey, THashTraits>& Other)
		: m_pBuckets(nullptr)
		, m_nCapacity(0)
		, m_nSize(0)
		, m_nTombstones(0)
	{
		operator = (Other);
	}

	// Constructs from a rvalue reference
	FHashSet(FHashSet<TKey, THashTraits>&& rOther) noexcept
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
	~FHashSet() { InternalDeallocate(); }

	// Clear set but do not deallocate memory
	void Clear();
	// Clear set and deallocate memory
	void ClearAndDeallocate();
	// Ensures no reallocation occurs for any size less than the specified
	void Reserve(int Size);
	// Inserts a key and returns true if it was not in the set
	bool Insert(const TKey& Key);
	// Removes a key and returns true if it was in the set
	bool Remove(const TKey& Key);
	// Returns true if the key is in the set
	bool Exists(const TKey& Key) const;
	// Returns the number of keys in the set
	F_INLINE int GetNum() const { return m_nSize; }
	// Returns true if set is empty
	F_INLINE bool IsEmpty() const { return m_nSize == 0; }

	// Copies the content of another set
	void operator = (const FHashSet<TKey, THashTraits>& Other);
	// Moves the content from another set
	void operator = (FHashSet<TKey, THashTraits>&& rOther) noexcept;
	// Equality comparison
	bool operator == (const FHashSet<TKey, THashTraits>& Other) const;
	// Inequality comparison
	bool operator != (const FHashSet<TKey, THashTraits>& Other) const { return !(*this == Other); }

	// Standard begin/end iterators
	F_INLINE LConstIterator begin() const { return LConstIterator(m_pBuckets, 0, m_nCapacity); }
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
// Description:	Resets tombstones too so they do not fill the buckets
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::Clear()
{
	for (int i = 0; i < m_nCapacity; i++)
	{
		if (!m_pBuckets[i].IsEmpty())
			m_pBuckets[i] = LBucket();
	}

	m_nSize = 0;
	m_nTombstones = 0;
}

// ----------------------------------------------------------------
// Function:	ClearAndDeallocate
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::ClearAndDeallocate()
{
	InternalDeallocate();

	m_nSize = 0;
	m_nTombstones = 0;
}

// ----------------------------------------------------------------
// Function:	Reserve
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::Reserve(int Size)
{
	const int NewCapacity = FMax(16, int(FMath::CeilPowerOfTwo(uint32(Size * 2))));
	if (NewCapacity > m_nCapacity)
		InternalRehash(NewCapacity);
}

// ----------------------------------------------------------------
// Function:	Insert
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
bool FHashSet<TKey, THashTraits>::Insert(const TKey& Key)
{
	InternalCheckLoadFactor();

	const uint32 Hash = THashTraits::Hash(Key);
	const int iIndex = InternalFindOrInsertBucket(Key, Hash);

	if (m_pBuckets[iIndex].IsOccupied())
		return false;

	if (m_pBuckets[iIndex].IsTombstone())
		--m_nTombstones;

	m_pBuckets[iIndex] = LBucket(Hash, Key);
	++m_nSize;

	return true;
}

// ----------------------------------------------------------------
// Function:	Remove
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
bool FHashSet<TKey, THashTraits>::Remove(const TKey& Key)
{
	if (m_nSize == 0)
		return false;

	const int iIndex = InternalFindBucket(Key, THashTraits::Hash(Key));
	if (iIndex < 0)
		return false;

	m_pBuckets[iIndex] = LBucket();
	m_pBuckets[iIndex].m_State = LBucket::LState::TOMBSTONE;
	--m_nSize;
	++m_nTombstones;

	return true;
}

// ----------------------------------------------------------------
// Function:	Exists
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
bool FHashSet<TKey, THashTraits>::Exists(const TKey& Key) const
{
	if (m_nSize == 0)
		return false;

	return InternalFindBucket(Key, THashTraits::Hash(Key)) >= 0;
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::operator = (const FHashSet<TKey, THashTraits>& Other)
{
	if (this == &Other)
		return;

	ClearAndDeallocate();

	if (Other.m_nSize > 0)
	{
		InternalAllocate(Other.m_nCapacity);

		for (int i = 0; i < Other.m_nCapacity; i++)
		{
			if (Other.m_pBuckets[i].IsOccupied())
				m_pBuckets[i] = Other.m_pBuckets[i];
		}

		// Only the occupied buckets are copied, so there are no tombstones
		m_nSize = Other.m_nSize;
	}
}

// ----------------------------------------------------------------
// Function:	operator =
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::operator = (FHashSet<TKey, THashTraits>&& rOther) noexcept
{
	if (this == &rOther)
		return;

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
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
bool FHashSet<TKey, THashTraits>::operator == (const FHashSet<TKey, THashTraits>& Other) const
{
	if (m_nSize != Other.m_nSize)
		return false;

	for (int i = 0; i < m_nCapacity; i++)
	{
		if (m_pBuckets[i].IsOccupied() && !Other.Exists(m_pBuckets[i].m_Key))
			return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	InternalFindBucket
// Description:	Returns the occupied bucket of the key or -1
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
int FHashSet<TKey, THashTraits>::InternalFindBucket(const TKey& Key, uint32 Hash) const
{
	if (m_nCapacity == 0)
		return -1;

	int iIndex = Hash & (m_nCapacity - 1);
	const int iStart = iIndex;

	do
	{
		// Only stop at truly empty buckets, not tombstones
		if (m_pBuckets[iIndex].IsEmpty())
			return -1;

		if (m_pBuckets[iIndex].IsOccupied() && m_pBuckets[iIndex].m_Hash == Hash && THashTraits::IsEqual(m_pBuckets[iIndex].m_Key, Key))
			return iIndex;

		iIndex = (iIndex + 1) & (m_nCapacity - 1);
	}
	while (iIndex != iStart);

	return -1;
}

// ----------------------------------------------------------------
// Function:	InternalFindOrInsertBucket
// Description:	Returns the occupied bucket of the key or the bucket to insert it in
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
int FHashSet<TKey, THashTraits>::InternalFindOrInsertBucket(const TKey& Key, uint32 Hash)
{
	F_ASSERT(m_nCapacity > 0);

	int iIndex = Hash & (m_nCapacity - 1);
	int iFirstTombstone = -1;
	const int iStart = iIndex;

	do
	{
		// Track first tombstone for potential reuse
		if (m_pBuckets[iIndex].IsTombstone() && iFirstTombstone < 0)
			iFirstTombstone = iIndex;

		// Stop at truly empty bucket and reuse the tombstone if one was found
		if (m_pBuckets[iIndex].IsEmpty())
			return iFirstTombstone >= 0 ? iFirstTombstone : iIndex;

		if (m_pBuckets[iIndex].IsOccupied() && m_pBuckets[iIndex].m_Hash == Hash && THashTraits::IsEqual(m_pBuckets[iIndex].m_Key, Key))
			return iIndex;

		iIndex = (iIndex + 1) & (m_nCapacity - 1);
	}
	while (iIndex != iStart);

	F_ASSERT_MSG(false, "Hash set is full");
	return -1;
}

// ----------------------------------------------------------------
// Function:	InternalCheckLoadFactor
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::InternalCheckLoadFactor()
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::InternalRehash(int NewCapacity)
{
	LBucket* pOldBuckets = m_pBuckets;
	const int nOldCapacity = m_nCapacity;

	m_pBuckets = nullptr;
	m_nCapacity = 0;

	InternalAllocate(NewCapacity);

	for (int i = 0; i < nOldCapacity; i++)
	{
		if (pOldBuckets[i].IsOccupied())
		{
			const int iNewIndex = InternalFindOrInsertBucket(pOldBuckets[i].m_Key, pOldBuckets[i].m_Hash);
			m_pBuckets[iNewIndex] = FMove(pOldBuckets[i]);
		}
	}

	delete[] pOldBuckets;
	m_nTombstones = 0;
}

// ----------------------------------------------------------------
// Function:	InternalAllocate
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::InternalAllocate(int Capacity)
{
	F_ASSERT(m_pBuckets == nullptr);
	F_ASSERT(Capacity > 0);

	m_pBuckets = new LBucket[Capacity];
	m_nCapacity = Capacity;
}

// ----------------------------------------------------------------
// Function:	InternalDeallocate
// Description:	N/A
// ----------------------------------------------------------------
template <typename TKey, typename THashTraits>
void FHashSet<TKey, THashTraits>::InternalDeallocate()
{
	delete[] m_pBuckets;
	m_pBuckets = nullptr;
	m_nCapacity = 0;
}
