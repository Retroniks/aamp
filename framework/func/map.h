// ----------------------------------------------------------------
// File: map.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MAP
#define FRAMEWORK_MAP

#include <framework/base/base.h>
#include <framework/func/vector.h>

namespace NFramework
{

	//
	// Map container
	//
	template <typename TKEY,typename TVALUE>
	class TMap
	{
		template <typename T1,typename T2>
		class TPair
		{
		public:
			TPair() { }
			TPair(const T1 &_Key,const T2 &_Value) : m_Key(_Key), m_Value(_Value) { }

			T1 m_Key;
			T2 m_Value;
		};

	public:
		TVALUE& operator [] (const TKEY &Key)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return m_Elements[i].m_Value;

			m_Elements.InsertLast(TPair<TKEY, TVALUE>(Key, TVALUE()));
			return m_Elements.GetLast().m_Value;

			/*
			int iStart = 0;
			int iEnd = m_Elements.GetLength() - 1;
			int iMiddle = m_Elements.GetLength() >> 1;

			while (iEnd != iStart)
			{
				if (_Key == m_Elements[iStart].m_Key)
					return m_Elements[iStart].m_Value;
				else if (_Key == m_Elements[iEnd].m_Key)
					return m_Elements[iEnd].m_Value;
				else if (_Key == m_Elements[iMiddle].m_Key)
					return m_Elements[iMiddle].m_Value;
				// Left side
				else if (_Key < m_Elements[iMiddle].m_Key)
				{
					iEnd = iMiddle;
					iMiddle = (iStart + iEnd) >> 1;
				}
				// Right side
				else if (_Key > m_Elements[iMiddle].m_Key)
				{
					iStart = iMiddle;
					iMiddle = (iStart + iEnd) >> 1;
				}
			}

			throw EException_InvalidArgument;
			*/
		}

		bool GetValue(const TKEY &Key, TVALUE &rValue)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
				{
					rValue = m_Elements[i].m_Value;
					return true;
				}

			return false;
		}

		bool IsKeyUsed(const TKEY &Key)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Key == Key)
					return true;

			return false;

			/*
			if (m_Elements.IsEmpty())
				return false;

			int iStart = 0;
			int iEnd = m_Elements.GetLength() - 1;
			int iMiddle = m_Elements.GetLength() >> 1;

			while (iEnd != iStart)
			{
				if (_Key == m_Elements[iStart].m_Key)
					return true;
				else if (_Key == m_Elements[iEnd].m_Key)
					return true;
				else if (_Key == m_Elements[iMiddle].m_Key)
					return true;
				// Left side
				else if (_Key < m_Elements[iMiddle].m_Key)
				{
					iEnd = iMiddle;
					iMiddle = (iStart + iEnd) >> 1;
				}
				// Right side
				else if (_Key > m_Elements[iMiddle].m_Key)
				{
					iStart = iMiddle;
					iMiddle = (iStart + iEnd) >> 1;
				}
			}

			return false;
			*/
		}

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

		int GetLength() const
		{
			return m_Elements.GetLength();
		}

	private:
		TVector< TPair<TKEY, TVALUE> > m_Elements;
	};

}

#endif
