// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atlaspacker.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "atlaspacker.h"
#include "image.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CAtlasPacker
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CAtlasPacker::CAtlasPacker(int x, int y, int w, int h)
{
	F_ASSERT(x >= 0 && y >= 0 && w >= 0 && h >= 0);

	m_bOccupied		= false;
	m_RectPos.x		= x;
	m_RectPos.y		= y;
	m_RectSize.x	= w;
	m_RectSize.y	= h;
	m_pChilds[0]	= 0x0;
	m_pChilds[1]	= 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CAtlasPacker
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CAtlasPacker::CAtlasPacker(const CImage &Image)
{
	m_bOccupied		= false;
	m_RectPos.x		= 0;
	m_RectPos.y		= 0;
	m_RectSize.x	= Image.GetWidth();
	m_RectSize.y	= Image.GetHeight();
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
// Function:	Pack
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CAtlasPacker::Pack(int Width, int Height, ivec2 &rPos)
{
	F_ASSERT(Width >= 0 && Height >= 0);

	if (IsLeaf())
	{
		if (m_bOccupied || Width > m_RectSize.x || Height > m_RectSize.y)
			return false;

		if (m_RectSize.x == Width && m_RectSize.y == Height)
		{
			m_bOccupied = true;
			rPos = m_RectPos; 
			return true;
		}

		// Split
		int dw = m_RectSize.x - Width;
		int dh = m_RectSize.y - Height;

		if (dh >= dw)
		{
			m_pChilds[0] = FNew CAtlasPacker(m_RectPos.x, m_RectPos.y, m_RectSize.x, Height);
			m_pChilds[1] = FNew CAtlasPacker(m_RectPos.x, m_RectPos.y + Height, m_RectSize.x, m_RectSize.y - Height);
		}
		else
		{
			m_pChilds[0] = FNew CAtlasPacker(m_RectPos.x, m_RectPos.y, Width, m_RectSize.y);
			m_pChilds[1] = FNew CAtlasPacker(m_RectPos.x + Width, m_RectPos.y, m_RectSize.x - Width, m_RectSize.y);
		}

		return m_pChilds[0]->Pack(Width, Height, rPos);
	}
	else
	{
		if (m_pChilds[0]->Pack(Width, Height, rPos))
			return true;

		return m_pChilds[1]->Pack(Width, Height, rPos);
	}
}
