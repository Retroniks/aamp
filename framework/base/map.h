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
		template <typename T1, typename T2>
		class TKeyValue
		{
		public:
			TKeyValue() { }
			TKeyValue(const T1 &Key, const T2 &Value) : m_Key(Key), m_Value(Value) { }

			bool operator == (const TKeyValue &Other) const { return m_Key == Other.m_Key; }

			T1 m_Key;
			T2 m_Value;
		};

		typedef TKeyValue<TKey, TValue> CKeyValue;

	public:
		// Iterator
		class CIterator
		{
			friend class TMap;

		public:
			CIterator() : m_pCurrent(0x0), m_pLast(0x0) { }
			CIterator(int Key, CKeyValue* pCurrent, const CKeyValue* pLast) : m_Key(Key), m_pCurrent(pCurrent), m_pLast(pLast) { }

			void Step()
			{
				Assert(m_pCurrent && m_pLast);
				++m_pCurrent;
			}

			TValue& operator * ()
			{
				Assert(m_pCurrent && m_pLast);
				return m_pCurrent->m_Value;
			}

			TValue& operator -> ()
			{
				Assert(m_pCurrent && m_pLast);
				return m_pCurrent->m_Value;
			}

			int GetKey() const { return m_Key; }
			bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }

		private:
			int m_Key;
			CKeyValue* m_pCurrent;
			const CKeyValue* m_pLast;
		};

		// Const iterator
		class CConstIterator
		{
			friend class TMap;

		public:
			CConstIterator() : m_pCurrent(0x0), m_pLast(0x0) { }
			CConstIterator(int Key, const CKeyValue* pCurrent, const CKeyValue* pLast) : m_Key(Key), m_pCurrent(pCurrent), m_pLast(pLast) { }

			void Step()
			{
				Assert(m_pCurrent && m_pLast);
				++m_pCurrent;
			}

			const TValue& operator * () const
			{
				Assert(m_pCurrent && m_pLast);
				return m_pCurrent->m_Value;
			}

			const TValue& operator -> () const
			{
				Assert(m_pCurrent && m_pLast);
				return m_pCurrent->m_Value;
			}

			int GetKey() const { return m_Key; }
			bool IsValid() const { return m_pCurrent != 0x0 && m_pCurrent <= m_pLast; }

		private:
			int m_Key;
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
				return CIterator(m_Elements[0].m_Key, &m_Elements[0], &m_Elements.GetLast());
		}

		CConstIterator GetIterator() const
		{
			if (m_Elements.IsEmpty())
				return CConstIterator();
			else
				return CConstIterator(m_Elements[0].m_Key, &m_Elements[0], &m_Elements.GetLast());
		}

		CIterator Find(const TKey &Key)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return CIterator(Key, &m_Elements[i], &m_Elements.GetLast());

			return CIterator();
		}

		CConstIterator Find(const TKey &Key) const
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return CConstIterator(Key, &m_Elements[i], &m_Elements.GetLast());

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

	private:
		TVector<CKeyValue> m_Elements;
	};

}

#endif
