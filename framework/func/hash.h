// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_HASH
#define FRAMEWORK_HASH

#include <foo/base/string.h>
#include <framework/base/base.h>
#include <framework/func/string.h>
#include <framework/func/nocopy.h>

//
// NFramework
//
namespace NFramework
{

	//
	//
	//
	template <typename T>
	class THashFunction
	{
	public:
		int32 Hash(T n, int32 Max)
		{
			return n % Max;
		}

		bool KeysEqual(T Key1, T Key2)
		{
			return Key1 == Key2;
		}
	};

	//
	template <>
	int32 THashFunction<const int8 *>::Hash(const int8 *pString, int32 Max)
	{
		int Len = NFoo::StringLength(pString);
		int Sum = Len;

		for (int i = 0; i < Len; i++)
			Sum += (uint8)pString[i];

		return Sum % Max;
	}

	//
	template <>
	int32 THashFunction<CString>::Hash(CString String, int32 Max)
	{
		int Len = String.GetLength();
		int Sum = Len;

		for (int i = 0; i < Len; i++)
			Sum += (uint8)String[i];

		return Sum % Max;
	}

	//
	template <>
	bool THashFunction<const int8 *>::KeysEqual(const int8 *pKey1, const int8 *pKey2)
	{
		return NFoo::StringCompare(pKey1, pKey2) == 0;
	}

	//
	template <>
	bool THashFunction<CString>::KeysEqual(CString Key1, CString Key2)
	{
		return Key1 == Key2;
	}

	//
	// THash
	//
	template <typename TKEY, typename TVALUE, int TLENGTH = 1024>
	class THash : public THashFunction<TKEY>, private CNonCopyable
	{
		//
		template <typename T1, typename T2>
		class TPair
		{
		public:
			TPair() { }
			TPair(const T1 &Key, const T2 &Value) : m_Key(Key), m_Value(Value) { }

			T1 m_Key;
			T2 m_Value;
		};

		//
		class CHashElement
		{
		public:
			TVector<TPair<TKEY,TVALUE>,1> m_Elements;
		};

	public:
		//
		THash()
		{
			m_Elements.SetLength(TLENGTH);
		}

		//
		void Insert(const TKEY &Key, const TVALUE &Value)
		{
			m_Elements[Hash(Key, TLENGTH)].m_Elements.InsertLast(TPair<TKEY, TVALUE>(Key, Value));
		}

		//
		bool InsertIfNoClone(const TKEY &Key, const TVALUE &Value)
		{
			if (Exists(Key))
				return false;

			m_Elements[Hash(Key, TLENGTH)].m_Elements.InsertLast(TPair<TKEY, TVALUE>(Key, Value));

			return true;
		}

		//
		bool Exists(const TKEY &Key)
		{
			int Index = Hash(Key, TLENGTH);

			if (m_Elements[Index].m_Elements.GetLength() == 1 && KeysEqual(Key, m_Elements[Index].m_Elements[0].m_Key))
				return true;
			else if (m_Elements[Index].m_Elements.GetLength() > 1)
			{
				for (int i = 0; i < m_Elements[Index].m_Elements.GetLength(); i++)
					if (KeysEqual(Key, m_Elements[Index].m_Elements[i].m_Key))
						return true;
			}

            return false;
		}

		//
		void Clear()
		{
			m_Elements.Clear();
			m_Elements.SetLength(TLENGTH);
		}

		//
		void DeleteAndClear()
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				for (int j = 0; j < m_Elements[i].m_Elements.GetLength(); j++)
					delete m_Elements[i].m_Elements[j].m_Value;

			Clear();
		}

		//
		int Size() const
		{
			return TLENGTH;
		}

		//
		const CHashElement& GetElementByIndex(int i) const
		{
			return m_Elements[i];
		}

		//
		TVALUE& operator [](const TKEY &Key)
		{
			int Index = Hash(Key, TLENGTH);

			if (m_Elements[Index].m_Elements.GetLength() == 1 && KeysEqual(Key, m_Elements[Index].m_Elements[0].m_Key))
				return m_Elements[Index].m_Elements[0].m_Value;
			else
			{
				for (int i = 0; i < m_Elements[Index].m_Elements.GetLength(); i++)
					if (KeysEqual(Key, m_Elements[Index].m_Elements[i].m_Key))
						return m_Elements[Index].m_Elements[i].m_Value;
			}

			throw EException_InvalidArgument;
		}

		//
		bool GetValue(const TKEY &Key, TVALUE &rValue)
		{
			int Index = Hash(Key, TLENGTH);

			if (m_Elements[Index].m_Elements.GetLength() == 1 && KeysEqual(Key, m_Elements[Index].m_Elements[0].m_Key))
			{
				rValue = m_Elements[Index].m_Elements[0].m_Value;
				return true;
			}
			else
			{
				for (int i = 0; i < m_Elements[Index].m_Elements.GetLength(); i++)
					if (KeysEqual(Key, m_Elements[Index].m_Elements[i].m_Key))
					{
						rValue = m_Elements[Index].m_Elements[i].m_Value;
						return true;
					}
			}

			return false;
		}

	private:
		TVector<CHashElement> m_Elements;
	};

}

#endif
