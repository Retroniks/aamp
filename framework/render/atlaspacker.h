// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atlaspacker.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_ATLASPACKER_H
#define FRAMEWORK_ATLASPACKER_H

#include <framework/math/vec2.h>

namespace NFramework
{
	class CImage;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CAtlasPacker
	// Description: Texture Atlas Packer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CAtlasPacker
	{
	public:
		CAtlasPacker(int x, int y, int w, int h);
		CAtlasPacker(const CImage &);
		~CAtlasPacker();

		bool			Pack(int Width, int Height, ivec2 &rPos);

	private:
		bool			IsLeaf() const { return m_pChilds[0] == 0x0 && m_pChilds[1] == 0x0; }

		bool			m_bOccupied;
		ivec2			m_RectPos;
		ivec2			m_RectSize;
		CAtlasPacker*	m_pChilds[2];
	};
}

#endif
