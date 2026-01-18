// ----------------------------------------------------------------
// File: unittest_codec.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/codec.h>
#include <framework/base/random/random.h>
#include <framework/base/container/array.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Function:	GenerateData
// Description: N/A
// ----------------------------------------------------------------
static void GenerateData(FFixedArray<uint8>& rArray)
{
	FRandom Rand;

	const int MinSize = F_KIBIBYTES(512);
	const int TotalSize = Rand.RandomUInt32(MinSize) + MinSize;

	rArray.SetNum(TotalSize);

	for (int i = 0; i < TotalSize; i++)
		rArray[i] = (uint8)Rand.RandomUInt32(255);
}

// ----------------------------------------------------------------
// Function:	RunCodecTest
// Description: N/A
// ----------------------------------------------------------------
template <typename TCodec>
static int RunCodecTest()
{
	FFixedArray<uint8> Data;
	GenerateData(Data);

	TCodec Codec;

	FMemoryReader Reader(Data.GetPtr(), Data.GetNum());
	FMemoryWriter Writer;
	if (!Codec.Encode(Reader, Writer))
		return __LINE__;

	FMemoryReader Reader2(Writer);
	FMemoryWriter Writer2;
	if (!Codec.Decode(Reader2, Writer2))
		return __LINE__;

	if (Writer2.GetSize() != Data.GetNum())
		return __LINE__;

	if (FMemory::Compare(Writer2.GetPtr(), Data.GetPtr(), Data.GetNum()) != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecRLE
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecRLE()
{
	return RunCodecTest<FCodec_RLE>();
}
F_UNITTEST_REGISTER("FCodec_RLE", FUnitTest_CodecRLE);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecHuffman
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecHuffman()
{
	return RunCodecTest<FCodec_Huffman>();
}
F_UNITTEST_REGISTER("FCodec_Huffman", FUnitTest_CodecHuffman);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecMiniZ
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecMiniZ()
{
	return RunCodecTest<FCodec_MiniZ>();
}
F_UNITTEST_REGISTER("FCodec_MiniZ", FUnitTest_CodecMiniZ);
