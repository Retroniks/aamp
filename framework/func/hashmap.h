// ----------------------------------------------------------------
// File: hashmap.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_HASHMAP
#define FRAMEWORK_HASHMAP

#include <foo/base/string.h>
#include <framework/func/string.h>
#include <framework/func/staticvector.h>
#include <framework/func/nocopy.h>
#include "hash.h"

namespace NFramework
{
	typedef const char * char_ptr;
	template <typename TKEY>
	class THashMapKey
	{
	public:
		uint32 GetHash(const TKEY &Key) { error, this function must to be implemented for this type }
		bool IsKeysEqual(const TKEY &a, const TKEY &b) { return a == b; }
	};

	template <> uint32 THashMapKey<CString>::GetHash(const CString &Key) { return NFramework::GetHash(Key); }
	template <> uint32 THashMapKey<char_ptr>::GetHash(const char_ptr &Key) { return NFramework::GetHash(Key); }
	template <> bool THashMapKey<char_ptr>::IsKeysEqual(const char_ptr &a, const char_ptr &b) { return NFoo::StringCompare(a, b) == 0; }

	//
	// Hash Map
	//
	template <typename TKEY, typename TVALUE, int TLENGTH = 2048> // Length must be 2^n
	class THashMap : public THashMapKey<TKEY>, private CNonCopyable
	{
		enum { HASH_MASK = TLENGTH-1 };

		template <typename T1, typename T2>
		class TPair
		{
		public:
			TPair() { }
			TPair(const T1 &Key, const T2 &Value) : m_Key(Key), m_Value(Value) { }

			T1 m_Key;
			T2 m_Value;
		};

		class CHashElement
		{
		public:
			TVector<TPair<TKEY, TVALUE>, 1> m_SubElements;
		};

	public:
		THashMap()
		{
			m_Elements.SetLength(TLENGTH);
		}

		TVALUE& operator [] (const TKEY &Key)
		{
			uint32 Hash = GetHash(Key) & HASH_MASK;
			int NumElements = m_Elements[Hash].m_SubElements.GetLength();

			if (NumElements == 1)
			{
				if (IsKeysEqual(Key, m_Elements[Hash].m_SubElements[0].m_Key))
					return m_Elements[Hash].m_SubElements[0].m_Value;				
			}
			else if (NumElements > 1)
			{
				for (int i = 0; i < m_Elements[Hash].m_SubElements.GetLength(); i++)
					if (IsKeysEqual(Key, m_Elements[Hash].m_SubElements[i].m_Key))
						return m_Elements[Hash].m_SubElements[i].m_Value;
			}

			// Insert
			m_Elements[Hash].m_SubElements.InsertLast( TPair<TKEY, TVALUE>(Key, TVALUE()) );
			return m_Elements[Hash].m_SubElements.GetLast().m_Value;
		}

		bool IsKeyUsed(const TKEY &Key)
		{
			uint32 Hash = GetHash(Key) & HASH_MASK;
			return m_Elements[Hash].m_SubElements.GetLength() > 0
		}

		void Clear()
		{
			m_Elements.Clear();
			m_Elements.SetLength(TLENGTH);
		}

		void DeleteAndClear()
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				for (int j = 0; j < m_Elements[i].m_SubElements.GetLength(); j++)
					delete m_Elements[i].m_SubElements[j].m_Value;

			Clear();
		}

		int GetSize() const
		{
			return TLENGTH;
		}

	private:
		TStaticVector<CHashElement> m_Elements;
	};
}

#endif
