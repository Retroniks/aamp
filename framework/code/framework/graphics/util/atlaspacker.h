// ----------------------------------------------------------------
// File: atlaspacker.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>

// ----------------------------------------------------------------
// Class:		FAtlasPacker
// Description:	Texture Atlas Packer
// ----------------------------------------------------------------
class FAtlasPacker
{
public:
	FAtlasPacker(const ivec2& RectSize);
	FAtlasPacker(const ivec2& RectPos, const ivec2& RectSize);
	~FAtlasPacker();

	// Pack the input rectangle and return it's position. Returns true if successful
	bool Pack(const ivec2& RectSize, ivec2& rRectPos);
	// Returns the rectangle dimensions
	const ivec2& GetDimensions() const { return m_RectSize; }

private:
	// Returns true if this is a leaf node
	bool IsLeaf() const { return m_pChilds[0] == nullptr && m_pChilds[1] == nullptr; }

private:
	FAtlasPacker* m_pChilds[2];
	ivec2 m_RectPos;
	ivec2 m_RectSize;
	ivec2 m_MaxFreeSize;
	bool m_bOccupied;
};
