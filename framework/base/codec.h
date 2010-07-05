// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: codec.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_CODEC_H
#define FRAMEWORK_CODEC_H

#include "class.h"
#include "array.h"
#include "stream.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCodec
// Description: Coder/decoder base class
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCodec : public FClass
{
	F_CLASS_DECLARE(FCodec, FClass);

public:
	virtual bool Encode(FInputStream &, FOutputStream &) pure;
	virtual bool Decode(FInputStream &, FOutputStream &) pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCodec_RLE
// Description: Run-length compressor
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCodec_RLE : public FCodec
{
	F_CLASS_DECLARE(FCodec_RLE, FCodec);

public:
	virtual bool Encode(FInputStream &, FOutputStream &);
	virtual bool Decode(FInputStream &, FOutputStream &);

private:
	void EncodeWriteRun(FOutputStream &, uint8 Byte, uint8 Count);
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCodec_Huffman
// Description: Huffman compressor
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCodec_Huffman : public FCodec
{
	F_CLASS_DECLARE(FCodec_Huffman, FCodec);

	struct FHuffmanNode
	{
		FHuffmanNode() : m_Byte(0), m_Count(0) { m_pChilds[0] = m_pChilds[1] = 0x0; }
		FHuffmanNode(uint8 Byte, uint32 Count) : m_Byte(Byte), m_Count(Count) { m_pChilds[0] = m_pChilds[1] = 0x0; }
		~FHuffmanNode() { delete m_pChilds[0]; delete m_pChilds[1]; }

		void ReadTable(FBitReader &);
		void WriteTable(FBitWriter &) const;
		void BuildBitCodes(FString pBitCodes[256], FString &rCurrent) const;

		static bool Compare(FHuffmanNode* const &pA, FHuffmanNode* const &pB, void *) { return pA->m_Count > pB->m_Count; }

		FHuffmanNode* m_pChilds[2];
		uint32 m_Count;
		uint8 m_Byte;
	};

public:
	virtual bool Encode(FInputStream &, FOutputStream &);
	virtual bool Decode(FInputStream &, FOutputStream &);
};

#endif
