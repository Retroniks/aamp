// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atlaspacker.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_ATLASPACKER_H
#define FRAMEWORK_ATLASPACKER_H

#include <framework/math/vec2.h>

class FImage;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FAtlasPacker
// Description: Texture Atlas Packer
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FAtlasPacker
{
public:
	FAtlasPacker(const FImage&);
	FAtlasPacker(const ivec2& RectPos, const ivec2& RectSize);
	~FAtlasPacker();

	bool Pack(const ivec2& RectSize, ivec2& rRectPos);

private:
	bool IsLeaf() const { return m_pChilds[0] == 0x0 && m_pChilds[1] == 0x0; }

	bool m_bOccupied;
	ivec2 m_RectPos;
	ivec2 m_RectSize;
	FAtlasPacker* m_pChilds[2];
};

#endif
