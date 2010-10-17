// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: map.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MAP
#define FRAMEWORK_MAP

#include "base.h"
#include "array.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMap
// Description: Map container
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
template <typename TKey, typename TValue>
class FMap
{
	class LKeyValue
	{
	public:
		LKeyValue() { }
		LKeyValue(const TKey& Key, const TValue& Value) : m_Key(Key), m_Value(Value) { }

		bool operator <  (const LKeyValue& Other) const { return m_Key < Other.m_Key; }
		bool operator == (const LKeyValue& Other) const { return m_Key == Other.m_Key; }

		TKey m_Key;
		TValue m_Value;
	};

public:
	// Iterator
	class LIterator
	{
		friend class FMap;

	public:
		LIterator() : m_pCurrent(0x0), m_pLast(0x0) { }
		LIterator(LKeyValue* pCurrent, const LKeyValue* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

		F_FORCEINLINE void operator ++ ()
		{
			F_ASSERT(IsValid());
			++m_pCurrent;
		}

		F_FORCEINLINE TValue& operator * ()
		{
			F_ASSERT(IsValid());
			return m_pCurrent->m_Value;
		}

		F_FORCEINLINE TValue* operator -> ()
		{
			F_ASSERT(IsValid());
			return &m_pCurrent->m_Value;
		}

		F_FORCEINLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pCurrent->m_Key; }
		F_FORCEINLINE bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }
		F_FORCEINLINE operator bool () const { return IsValid(); }

	private:
		LKeyValue* m_pCurrent;
		const LKeyValue* m_pLast;
	};

	// Const iterator
	class LConstIterator
	{
		friend class FMap;

	public:
		LConstIterator() : m_pCurrent(0x0), m_pLast(0x0) { }
		LConstIterator(const LKeyValue* pCurrent, const LKeyValue* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

		F_FORCEINLINE void operator ++ ()
		{
			F_ASSERT(IsValid());
			++m_pCurrent;
		}

		F_FORCEINLINE const TValue& operator * () const
		{
			F_ASSERT(IsValid());
			return m_pCurrent->m_Value;
		}

		F_FORCEINLINE const TValue* operator -> () const
		{
			F_ASSERT(IsValid());
			return &m_pCurrent->m_Value;
		}

		F_FORCEINLINE const TKey& GetKey() const { F_ASSERT(IsValid()); return m_pCurrent->m_Key; }
		F_FORCEINLINE bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }
		F_FORCEINLINE operator bool () const { return IsValid(); }

	private:
		const LKeyValue* m_pCurrent;
		const LKeyValue* m_pLast;
	};

public:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Clear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void Clear()
	{
		m_Array.Clear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	ClearAndDeallocate
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void ClearAndDeallocate()
	{
		m_Array.ClearAndDeallocate();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	DeleteClear
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void DeleteClear()
	{
		for (int i = 0; i < m_Array.GetSize(); i++)
			F_SAFEDELETE(m_Array[i].m_Value);

		m_Array.Clear();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Reserve
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	void Reserve(int Size)
	{
		m_Array.Reserve(Size);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetIterator
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	LIterator GetIterator()
	{
		if (m_Array.IsEmpty())
			return LIterator();
		else
			return LIterator(&m_Array.GetFirst(), &m_Array.GetLast());
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetIterator
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	LConstIterator GetIterator() const
	{
		if (m_Array.IsEmpty())
			return LConstIterator();
		else
			return LConstIterator(&m_Array.GetFirst(), &m_Array.GetLast());
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Find
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	LIterator Find(const TKey& Key)
	{
		int i;

		if (BinarySearch(Key, i))
			return LIterator(&m_Array[i], &m_Array.GetLast());

		return LIterator();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Find
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	LConstIterator Find(const TKey& Key) const
	{
		int i;

		if (BinarySearch(Key, i))
			return LConstIterator(&m_Array[i], &m_Array.GetLast());

		return LConstIterator();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsKeyUsed
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool IsKeyUsed(const TKey& Key) const
	{
		int i;
		return BinarySearch(Key, i);
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	Remove
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	LIterator Remove(const LIterator& It)
	{
		int i = m_Array.Find(*It.m_pCurrent);
		m_Array.RemoveAt(i);

		if (m_Array.IsValidIndex(i))
			return LIterator(&m_Array[i], &m_Array.GetLast());

		return LIterator();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator []
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	TValue& operator [] (const TKey& Key)
	{
		int i;

		if (BinarySearch(Key, i))
			return m_Array[i].m_Value;

		return InsertAt(i, LKeyValue(Key, TValue()));
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	operator []
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	const TValue& operator [] (const TKey& Key) const
	{
		int i;

		if (BinarySearch(Key, i))
			return m_Array[i].m_Value;

		static TValue DummyValue;
		return DummyValue;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	GetSize
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	int GetSize() const
	{
		return m_Array.GetSize();
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	IsEmpty
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool IsEmpty() const
	{
		return m_Array.IsEmpty();
	}

private:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	InsertAt
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	TValue& InsertAt(int Index, const LKeyValue& KeyValue)
	{
		m_Array.InsertAt(Index, KeyValue);
		return m_Array[Index].m_Value;
	}

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Function:	BinarySearch
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	bool BinarySearch(const TKey& Key, int& rIndex) const
	{
		int nSize = m_Array.GetSize();
		int iHigh = nSize;
		int iLow = 0;
		int iMid;

		while (iLow < iHigh)
		{
			iMid = (iLow + iHigh) / 2;

			if (m_Array[iMid].m_Key < Key)
				iLow = iMid + 1;
			else
				iHigh = iMid;
		}

		rIndex = iLow;

		return iLow < nSize && m_Array[iLow].m_Key == Key;
	}

private:
	FArray<LKeyValue> m_Array;
};

#endif
