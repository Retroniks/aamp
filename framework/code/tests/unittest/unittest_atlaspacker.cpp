// ----------------------------------------------------------------
// File: unittest_atlaspacker.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/util/atlaspacker.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFAtlasPacker_FragmentedSpace
// Description:	Free-space bounds must not reject rectangles that fit a remaining leaf
// ----------------------------------------------------------------
static int TestFAtlasPacker_FragmentedSpace()
{
	FAtlasPacker Packer(ivec2(12, 12));
	ivec2 Position;
	if (!Packer.Pack(ivec2(10, 10), Position) || Position != ivec2(0, 0))
		return __LINE__;
	if (Packer.Pack(ivec2(3, 3), Position))
		return __LINE__;
	if (!Packer.Pack(ivec2(2, 10), Position) || Position != ivec2(10, 0))
		return __LINE__;
	if (!Packer.Pack(ivec2(12, 2), Position) || Position != ivec2(0, 10))
		return __LINE__;
	if (Packer.Pack(ivec2(1, 1), Position))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFAtlasPacker_FullAtlas
// Description:	Thousands of insertions must fill the atlas without overlapping or moving rectangles
// ----------------------------------------------------------------
static int TestFAtlasPacker_FullAtlas()
{
	FAtlasPacker Packer(ivec2(7, 13), ivec2(128, 128));
	bool aOccupied[64 * 64] = {};
	ivec2 Position;
	for (int i = 0; i < 64 * 64; i++)
	{
		if (!Packer.Pack(ivec2(2, 2), Position))
			return __LINE__;
		const ivec2 Local = Position - ivec2(7, 13);
		if (Local.x < 0 || Local.y < 0 || Local.x >= 128 || Local.y >= 128 || Local.x % 2 != 0 || Local.y % 2 != 0)
			return __LINE__;
		const int Index = Local.y / 2 * 64 + Local.x / 2;
		if (aOccupied[Index])
			return __LINE__;
		aOccupied[Index] = true;
	}
	if (Packer.Pack(ivec2(1, 1), Position))
		return __LINE__;

	return 0;
}

F_UNITTEST_REGISTER("FAtlasPacker", "FragmentedSpace", TestFAtlasPacker_FragmentedSpace);
F_UNITTEST_REGISTER("FAtlasPacker", "FullAtlas", TestFAtlasPacker_FullAtlas);
