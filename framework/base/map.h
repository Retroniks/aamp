// ----------------------------------------------------------------
// File: map.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MAP
#define FRAMEWORK_MAP

#include "base.h"
#include "vector.h"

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
				Assert(IsValid());
				++m_pCurrent;
			}

			TValue& operator * ()
			{
				Assert(IsValid());
				return m_pCurrent->m_Value;
			}

			TValue& operator -> ()
			{
				Assert(IsValid());
				return m_pCurrent->m_Value;
			}

			const TKey& GetKey() const { Assert(IsValid()); return m_pCurrent->m_Key; }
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
				Assert(IsValid());
				++m_pCurrent;
			}

			const TValue& operator * () const
			{
				Assert(IsValid());
				return m_pCurrent->m_Value;
			}

			const TValue& operator -> () const
			{
				Assert(IsValid());
				return m_pCurrent->m_Value;
			}

			const TKey& GetKey() const { Assert(IsValid()); return m_pCurrent->m_Key; }
			bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }

		private:
			const CKeyValue* m_pCurrent;
			const CKeyValue* m_pLast;
		};

	public:
		void Clear()
		{
			m_Elements.Clear();
		}

		void DeleteAndClear()
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				SafeDelete(m_Elements[i].m_Value);

			m_Elements.Clear();
		}

		CIterator GetIterator()
		{
			if (m_Elements.IsEmpty())
				return CIterator();
			else
				return CIterator(&m_Elements.GetFirst(), &m_Elements.GetLast());
		}

		CConstIterator GetIterator() const
		{
			if (m_Elements.IsEmpty())
				return CConstIterator();
			else
				return CConstIterator(&m_Elements.GetFirst(), &m_Elements.GetLast());
		}

		CIterator Find(const TKey &Key)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return CIterator(&m_Elements[i], &m_Elements.GetLast());

			return CIterator();
		}

		CConstIterator Find(const TKey &Key) const
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return CConstIterator(&m_Elements[i], &m_Elements.GetLast());

			return CConstIterator();
		}

		void Erase(const CIterator &It)
		{
			m_Elements.EraseElement(*It.m_pCurrent);
		}

		TValue& operator [] (const TKey &Key)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return m_Elements[i].m_Value;

			m_Elements.InsertLast(CKeyValue(Key, TValue()));
			return m_Elements.GetLast().m_Value;
		}

		const TValue& operator [] (const TKey &Key) const
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return m_Elements[i].m_Value;

			m_Elements.InsertLast(CKeyValue(Key, TValue()));
			return m_Elements.GetLast().m_Value;
		}

		int GetSize() const
		{
			return m_Elements.GetLength();
		}

	private:
		TVector<CKeyValue> m_Elements;
	};

}

#endif
