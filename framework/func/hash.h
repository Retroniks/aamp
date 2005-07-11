// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef __HASH_H__
#define __HASH_H__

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
		int32 Hash(T _n, int32 _Max)
		{
			return _n % _Max;
		}

		bool KeysEqual(T _Key1, T _Key2)
		{
			return _Key1 == _Key2;
		}
	};

	//
	template <>
	int32 THashFunction<const int8 *>::Hash(const int8 *_pString, int32 _Max)
	{
		int Len = NFoo::StringLength(_pString);
		int Sum = Len;

		for (int i = 0; i < Len; i++)
			Sum += (uint8)_pString[i];

		return Sum % _Max;
	}

	//
	template <>
	int32 THashFunction<CString>::Hash(CString _String, int32 _Max)
	{
		int Len = _String.Length();
		int Sum = Len;

		for (int i = 0; i < Len; i++)
			Sum += (uint8)_String[i];

		return Sum % _Max;
	}

	//
	template <>
	bool THashFunction<const int8 *>::KeysEqual(const int8 *_pKey1, const int8 *_pKey2)
	{
		return NFoo::StringCompare(_pKey1,_pKey2) == 0;
	}

	//
	template <>
	bool THashFunction<CString>::KeysEqual(CString _Key1, CString _Key2)
	{
		return _Key1 == _Key2;
	}

	//
	// THash
	//
	template <typename TKEY,typename TVALUE,int TLENGTH = 1024>
	class THash : public THashFunction<TKEY>, private CNonCopyable
	{
		//
		template <typename T1,typename T2>
		class TPair
		{
		public:
			TPair() { }
			TPair(const T1 &_Key,const T2 &_Value) : m_Key(_Key), m_Value(_Value) { }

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
		void Insert(const TKEY &_Key,const TVALUE &_Value)
		{
			m_Elements[Hash(_Key,TLENGTH)].m_Elements.InsertLast(TPair<TKEY,TVALUE>(_Key,_Value));
		}

		//
		bool InsertIfNoClone(const TKEY &_Key,const TVALUE &_Value)
		{
			if (Exists(_Key))
				return false;

			m_Elements[Hash(_Key,TLENGTH)].m_Elements.InsertLast(TPair<TKEY,TVALUE>(_Key,_Value));

			return true;
		}

		//
		bool Exists(const TKEY &_Key)
		{
			int Index = Hash(_Key,TLENGTH);

			if (m_Elements[Index].m_Elements.Length() == 1 && KeysEqual(_Key, m_Elements[Index].m_Elements[0].m_Key))
				return true;
			else if (m_Elements[Index].m_Elements.Length() > 1)
			{
				for (int i = 0; i < m_Elements[Index].m_Elements.Length(); i++)
					if (KeysEqual(_Key, m_Elements[Index].m_Elements[i].m_Key))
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
			for (int i = 0; i < m_Elements.Length(); i++)
				for (int j = 0; j < m_Elements[i].m_Elements.Length(); j++)
					delete m_Elements[i].m_Elements[j].m_Value;

			Clear();
		}

		//
		int Size() const
		{
			return TLENGTH;
		}

		//
		const CHashElement& GetElementByIndex(int _Index) const
		{
			return m_Elements[_Index];
		}

		//
		TVALUE& operator [](const TKEY &_Key)
		{
			int Index = Hash(_Key,TLENGTH);

			if (m_Elements[Index].m_Elements.Length() == 1 && KeysEqual(_Key, m_Elements[Index].m_Elements[0].m_Key))
				return m_Elements[Index].m_Elements[0].m_Value;
			else
			{
				for (int i = 0; i < m_Elements[Index].m_Elements.Length(); i++)
					if (KeysEqual(_Key, m_Elements[Index].m_Elements[i].m_Key))
						return m_Elements[Index].m_Elements[i].m_Value;
			}

			throw EException_InvalidArgument;
		}

	private:
		TVector<CHashElement> m_Elements;
	};

}

#endif
