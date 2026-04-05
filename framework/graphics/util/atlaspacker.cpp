// ----------------------------------------------------------------
// File: atlaspacker.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "atlaspacker.h"

// ----------------------------------------------------------------
// Function:	FAtlasPacker
// Description:	N/A
// ----------------------------------------------------------------
FAtlasPacker::FAtlasPacker(const ivec2& RectSize)
{
	F_ASSERT(RectSize.x >= 0 && RectSize.y >= 0);

	m_bOccupied = false;
	m_RectPos = ivec2(0, 0);
	m_RectSize = RectSize;
	m_pChilds[0] = nullptr;
	m_pChilds[1] = nullptr;
}

// ----------------------------------------------------------------
// Function:	FAtlasPacker
// Description: N/A
// ----------------------------------------------------------------
FAtlasPacker::FAtlasPacker(const ivec2& RectPos, const ivec2& RectSize)
{
	F_ASSERT(RectPos.x >= 0 && RectPos.y >= 0 && RectSize.x >= 0 && RectSize.y >= 0);

	m_bOccupied = false;
	m_RectPos = RectPos;
	m_RectSize = RectSize;
	m_pChilds[0] = nullptr;
	m_pChilds[1] = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FAtlasPacker
// Description: N/A
// ----------------------------------------------------------------
FAtlasPacker::~FAtlasPacker()
{
	delete m_pChilds[0];
	delete m_pChilds[1];
}

// ----------------------------------------------------------------
// Function:	Pack
// Description: N/A
// ----------------------------------------------------------------
bool FAtlasPacker::Pack(const ivec2& RectSize, ivec2& rRectPos)
{
	F_ASSERT(RectSize.x > 0 && RectSize.y > 0);

	if (IsLeaf())
	{
		if (m_bOccupied || RectSize.x > m_RectSize.x || RectSize.y > m_RectSize.y)
			return false;

		if (m_RectSize.x == RectSize.x && m_RectSize.y == RectSize.y)
		{
			m_bOccupied = true;
			rRectPos = m_RectPos;
			return true;
		}

		// Decide which way to split
		const int dw = m_RectSize.x - RectSize.x;
		const int dh = m_RectSize.y - RectSize.y;

		if (dh >= dw)
		{
			// Horizontal split
			m_pChilds[0] = new FAtlasPacker(ivec2(m_RectPos.x, m_RectPos.y),				ivec2(m_RectSize.x, RectSize.y)					);
			m_pChilds[1] = new FAtlasPacker(ivec2(m_RectPos.x, m_RectPos.y + RectSize.y),	ivec2(m_RectSize.x, m_RectSize.y - RectSize.y)	);
		}
		else
		{
			// Vertical split
			m_pChilds[0] = new FAtlasPacker(ivec2(m_RectPos.x, m_RectPos.y),				ivec2(RectSize.x, m_RectSize.y)					);
			m_pChilds[1] = new FAtlasPacker(ivec2(m_RectPos.x + RectSize.x, m_RectPos.y),	ivec2(m_RectSize.x - RectSize.x, m_RectSize.y)	);
		}

		return m_pChilds[0]->Pack(RectSize, rRectPos);
	}
	else
	{
		F_ANALYSIS_ASSUME(m_pChilds[0] != nullptr && m_pChilds[1] != nullptr);

		if (m_pChilds[0]->Pack(RectSize, rRectPos))
			return true;

		return m_pChilds[1]->Pack(RectSize, rRectPos);
	}
}
