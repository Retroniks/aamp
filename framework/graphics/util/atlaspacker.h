// ----------------------------------------------------------------
// File: atlaspacker.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>

class FBitmap;

// ----------------------------------------------------------------
// Class:		FAtlasPacker
// Description: Texture Atlas Packer
// ----------------------------------------------------------------
class FAtlasPacker
{
public:
	FAtlasPacker(const FBitmap&);
	FAtlasPacker(const ivec2& RectPos, const ivec2& RectSize);
	~FAtlasPacker();

	bool Pack(const ivec2& RectSize, ivec2& rRectPos);

private:
	bool IsLeaf() const { return m_pChilds[0] == nullptr && m_pChilds[1] == nullptr; }

	bool m_bOccupied;
	ivec2 m_RectPos;
	ivec2 m_RectSize;
	FAtlasPacker* m_pChilds[2];
};
