// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atlaspacker.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "atlaspacker.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CAtlasPacker
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CAtlasPacker::CAtlasPacker(int x, int y, int w, int h)
{
	m_bOccupied		= false;
	m_RectPos.x		= x;
	m_RectPos.y		= y;
	m_RectSize.x	= w;
	m_RectSize.y	= h;
	m_pChilds[0]	= 0x0;
	m_pChilds[1]	= 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CAtlasPacker
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CAtlasPacker::~CAtlasPacker()
{
	F_SAFEDELETE(m_pChilds[0]);
	F_SAFEDELETE(m_pChilds[1]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CAtlasPacker::Clear()
{
	F_SAFEDELETE(m_pChilds[0]);
	F_SAFEDELETE(m_pChilds[1]);

	m_bOccupied		= false;
	m_pChilds[0]	= 0x0;
	m_pChilds[1]	= 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Reserve
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CAtlasPacker::Reserve(int Width, int Height, CRect &rRect)
{
	if (IsLeaf())
	{
		if (m_bOccupied || Width > m_RectSize.x || Height > m_RectSize.y)
			return false;

		if (m_RectSize.x == Width && m_RectSize.y == Height)
		{
			m_bOccupied = true;
			rRect = CRect(m_RectPos, m_RectSize - m_RectPos); 
			return true;
		}

		// Split
		int dw = m_RectSize.x - Width;
		int dh = m_RectSize.y - Height;

		if (dh >= dw)
		{
			m_pChilds[0] = new CAtlasPacker(m_RectPos.x, m_RectPos.y, m_RectSize.x, Height);
			m_pChilds[1] = new CAtlasPacker(m_RectPos.x, m_RectPos.y + Height, m_RectSize.x, m_RectSize.y - Height);
		}
		else
		{
			m_pChilds[0] = new CAtlasPacker(m_RectPos.x, m_RectPos.y, Width, m_RectSize.y);
			m_pChilds[1] = new CAtlasPacker(m_RectPos.x + Width, m_RectPos.y, m_RectSize.x - Width, m_RectSize.y);
		}

		return m_pChilds[0]->Reserve(Width, Height, rRect);
	}
	else
	{
		if (m_pChilds[0]->Reserve(Width, Height, rRect))
			return true;

		return m_pChilds[1]->Reserve(Width, Height, rRect);
	}
}
