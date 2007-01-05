// ----------------------------------------------------------------
// File: map.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MAP
#define FRAMEWORK_MAP

#include <framework/base/base.h>
#include <framework/func/vector.h>

#error buggy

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
		void Insert(const TKEY &_Key,const TVALUE &_Value)
		{
			for (int i = 0; i < m_Elements.GetLength(); i++)
				if (m_Elements[i].m_Value > _Value)
				{
					// Insert here
					return;
				}

			m_Elements.InsertLast(TPair<TKEY,TVALUE>(_Key,_Value));
		}
		
		void Clear()
		{
			m_Elements.Clear();
		}

		bool Exists(const TKEY &_Key)
		{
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
		}

		TVALUE& operator [](const TKEY &_Key)
		{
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
		}

	private:
		TVector< TPair<TKEY,TVALUE> > m_Elements;
	};

}

#endif
