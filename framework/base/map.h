// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: map.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MAP
#define FRAMEWORK_MAP

#include "base.h"
#include "array.h"

namespace NFramework
{
	// Map container
	template <typename TKey, typename TValue>
	class TMap
	{
		class CKeyValue
		{
		public:
			CKeyValue() { }
			CKeyValue(const TKey &Key, const TValue &Value) : m_Key(Key), m_Value(Value) { }

			bool operator <  (const CKeyValue &Other) const { return m_Key < Other.m_Key; }
			bool operator == (const CKeyValue &Other) const { return m_Key == Other.m_Key; }

			TKey m_Key;
			TValue m_Value;
		};

	public:
		// Iterator
		class CIterator
		{
			friend class TMap;

		public:
			CIterator() : m_pCurrent(0x0), m_pLast(0x0) { }
			CIterator(CKeyValue* pCurrent, const CKeyValue* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

			void operator ++ ()
			{
				FW_ASSERT(IsValid());
				++m_pCurrent;
			}

			TValue& operator * ()
			{
				FW_ASSERT(IsValid());
				return m_pCurrent->m_Value;
			}

			TValue* operator -> ()
			{
				FW_ASSERT(IsValid());
				return &m_pCurrent->m_Value;
			}

			const TKey& GetKey() const { FW_ASSERT(IsValid()); return m_pCurrent->m_Key; }
			bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }

		private:
			CKeyValue* m_pCurrent;
			const CKeyValue* m_pLast;
		};

		// Const iterator
		class CConstIterator
		{
			friend class TMap;

		public:
			CConstIterator() : m_pCurrent(0x0), m_pLast(0x0) { }
			CConstIterator(const CKeyValue* pCurrent, const CKeyValue* pLast) : m_pCurrent(pCurrent), m_pLast(pLast) { }

			void operator ++ ()
			{
				FW_ASSERT(IsValid());
				++m_pCurrent;
			}

			const TValue& operator * () const
			{
				FW_ASSERT(IsValid());
				return m_pCurrent->m_Value;
			}

			const TValue* operator -> () const
			{
				FW_ASSERT(IsValid());
				return &m_pCurrent->m_Value;
			}

			const TKey& GetKey() const { FW_ASSERT(IsValid()); return m_pCurrent->m_Key; }
			bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }

		private:
			const CKeyValue* m_pCurrent;
			const CKeyValue* m_pLast;
		};

	public:
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Clear
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void Clear()
		{
			m_Elements.Clear();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	ClearAndDeallocate
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void ClearAndDeallocate()
		{
			m_Elements.ClearAndDeallocate();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	DeleteClear
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void DeleteClear()
		{
			for (int i = 0; i < m_Elements.GetSize(); i++)
				FW_SAFEDELETE(m_Elements[i].m_Value);

			m_Elements.Clear();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Reserve
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		void Reserve(int Size)
		{
			m_Elements.Reserve(Size);
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetIterator
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator GetIterator()
		{
			if (m_Elements.IsEmpty())
				return CIterator();
			else
				return CIterator(&m_Elements.GetFirst(), &m_Elements.GetLast());
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetIterator
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CConstIterator GetIterator() const
		{
			if (m_Elements.IsEmpty())
				return CConstIterator();
			else
				return CConstIterator(&m_Elements.GetFirst(), &m_Elements.GetLast());
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Find
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator Find(const TKey &Key)
		{
			int i;

			if (BinarySearch(Key, i))
				return CIterator(&m_Elements[i], &m_Elements.GetLast());

			return CIterator();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Find
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CConstIterator Find(const TKey &Key) const
		{
			int i;

			if (BinarySearch(Key, i))
				return CConstIterator(&m_Elements[i], &m_Elements.GetLast());

			return CConstIterator();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	Remove
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		CIterator Remove(const CIterator &It)
		{
			int i = m_Elements.Find(*It.m_pCurrent);
			m_Elements.RemoveAt(i);

			if (m_Elements.IsValidIndex(i))
				return CIterator(&m_Elements[i], &m_Elements.GetLast());

			return CIterator();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	operator []
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TValue& operator [] (const TKey &Key)
		{
			int i;

			if (BinarySearch(Key, i))
				return m_Elements[i].m_Value;

			return InsertAt(i, CKeyValue(Key, TValue()));
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	operator []
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		const TValue& operator [] (const TKey &Key) const
		{
			int i;

			if (BinarySearch(Key, i))
				return m_Elements[i].m_Value;

			static TValue DummyValue;
			return DummyValue;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	GetSize
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		int GetSize() const
		{
			return m_Elements.GetSize();
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	IsEmpty
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool IsEmpty() const
		{
			return m_Elements.IsEmpty();
		}

	private:
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	InsertAt
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		TValue& InsertAt(int Index, const CKeyValue &KeyValue)
		{
			m_Elements.InsertAt(Index, KeyValue);
			return m_Elements[Index].m_Value;
		}

		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Function:	BinarySearch
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		bool BinarySearch(const TKey &Key, int &rIndex) const
		{
			int Size = m_Elements.GetSize();
			int iHigh = Size;
			int iLow = 0;
			int iMid;

			while (iLow < iHigh)
			{
				iMid = (iLow + iHigh) / 2;
				
				if (m_Elements[iMid].m_Key < Key)
					iLow = iMid + 1;
				else
					iHigh = iMid;
			}

			rIndex = iLow;

			return iLow < Size && m_Elements[iLow].m_Key == Key;
		}

	private:
		TArray<CKeyValue> m_Elements;
	};
}

#endif
