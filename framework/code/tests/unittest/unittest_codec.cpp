// ----------------------------------------------------------------
// File: unittest_codec.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/codec_huffman.h>
#include <framework/base/io/codec_miniz.h>
#include <framework/base/io/codec_rle.h>
#include <framework/base/io/codec_xor.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/memory/memory.h>
#include <framework/base/random/random.h>
#include <framework/base/container/array.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	GenerateData
// Description:	N/A
// ----------------------------------------------------------------
static void GenerateData(FFixedArray<uint8>& rArray)
{
	const int Size = F_MEBIBYTES(2);

	rArray.SetNum(Size);

	FRandom Rand;
	for (int i = 0; i < Size; i++)
		rArray[i] = (uint8)Rand.RandomUInt32(0, 255);
}

// ----------------------------------------------------------------
// Function:	RunCodecTest
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecRLE()
{
	return RunCodecTest<FCodec_RLE>();
}
F_UNITTEST_REGISTER("FCodec", "RLE", FUnitTest_CodecRLE);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecHuffman
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecHuffman()
{
	return RunCodecTest<FCodec_Huffman>();
}
F_UNITTEST_REGISTER("FCodec", "Huffman", FUnitTest_CodecHuffman);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecHuffmanEdges
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecHuffmanEdges()
{
	FCodec_Huffman Codec;

	{
		FMemoryReader Reader(nullptr, 0);
		FMemoryWriter Writer;
		if (!Codec.Encode(Reader, Writer))
			return __LINE__;

		FMemoryReader EncodedReader(Writer);
		FMemoryWriter DecodedWriter;
		if (!Codec.Decode(EncodedReader, DecodedWriter))
			return __LINE__;
		if (DecodedWriter.GetSize() != 0)
			return __LINE__;
	}

	{
		const uint8 Data[] = { 7, 7, 7, 7, 7 };
		FMemoryReader Reader(Data, sizeof(Data));
		FMemoryWriter Writer;
		if (!Codec.Encode(Reader, Writer))
			return __LINE__;

		FMemoryReader EncodedReader(Writer);
		FMemoryWriter DecodedWriter;
		if (!Codec.Decode(EncodedReader, DecodedWriter))
			return __LINE__;
		if (DecodedWriter.GetSize() != sizeof(Data))
			return __LINE__;
		if (FMemory::Compare(DecodedWriter.GetPtr(), Data, sizeof(Data)) != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FCodec", "HuffmanEdges", FUnitTest_CodecHuffmanEdges);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecMiniZ
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecMiniZ()
{
	return RunCodecTest<FCodec_MiniZ>();
}
F_UNITTEST_REGISTER("FCodec", "MiniZ", FUnitTest_CodecMiniZ);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecXor
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecXor()
{
	return RunCodecTest<FCodec_Xor>();
}
F_UNITTEST_REGISTER("FCodec", "Xor", FUnitTest_CodecXor);

// ----------------------------------------------------------------
// Function:	FUnitTest_CodecXorKey
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_CodecXorKey()
{
	const uint8 Data[] = { 'h', 'e', 'l', 'l', 'o', 0, 255, 'h', 'e', 'l', 'l', 'o' };

	FCodec_Xor Codec(0x5A);
	FMemoryReader Reader(Data, sizeof(Data));
	FMemoryWriter Writer;
	if (!Codec.Encode(Reader, Writer))
		return __LINE__;

	// Every byte is XORed with the key so repeated data stays repeated
	if (Writer.GetSize() != sizeof(Data))
		return __LINE__;

	const uint8* pEncoded = static_cast<const uint8*>(Writer.GetPtr());
	for (int i = 0; i < int(sizeof(Data)); i++)
	{
		if (pEncoded[i] != (Data[i] ^ 0x5A))
			return __LINE__;
	}
	if (FMemory::Compare(pEncoded, pEncoded + 7, 5) != 0)
		return __LINE__;

	// The default key gives different data than another key
	FCodec_Xor DefaultCodec;
	FMemoryReader DefaultReader(Data, sizeof(Data));
	FMemoryWriter DefaultWriter;
	if (!DefaultCodec.Encode(DefaultReader, DefaultWriter))
		return __LINE__;
	if (FMemory::Compare(DefaultWriter.GetPtr(), pEncoded, sizeof(Data)) == 0)
		return __LINE__;

	return 0;
}
F_UNITTEST_REGISTER("FCodec", "XorKey", FUnitTest_CodecXorKey);
