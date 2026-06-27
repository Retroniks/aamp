// ----------------------------------------------------------------
// File: codec.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/bitstream.h>

// ----------------------------------------------------------------
// Class:		FCodec
// Description:	Coder/decoder base class
// ----------------------------------------------------------------
class FCodec : public FClass
{
	F_CLASS_DECLARE(FCodec, FClass);

public:
	virtual bool Encode(FReader&, FWriter&) pure;
	virtual bool Decode(FReader&, FWriter&) pure;
};

// ----------------------------------------------------------------
// Class:		FCodec_RLE
// Description:	Run-length compressor
// ----------------------------------------------------------------
class FCodec_RLE : public FCodec
{
	F_CLASS_DECLARE(FCodec_RLE, FCodec);

public:
	virtual bool Encode(FReader&, FWriter&) override;
	virtual bool Decode(FReader&, FWriter&) override;

private:
	void EncodeWriteRun(FWriter&, uint8 Byte, uint8 Count);
};

// ----------------------------------------------------------------
// Class:		FCodec_Huffman
// Description:	Huffman compressor
// ----------------------------------------------------------------
class FCodec_Huffman : public FCodec
{
	F_CLASS_DECLARE(FCodec_Huffman, FCodec);

	struct LNodeAllocator;

	// ----------------------------------------------------------------
	// Class:		LHuffmanNode
	// Description:	Huffman node
	// ----------------------------------------------------------------
	struct LHuffmanNode
	{
		LHuffmanNode() : m_Count(0), m_Byte(0) { m_pChilds[0] = m_pChilds[1] = nullptr; }
		LHuffmanNode(uint8 Byte, uint32 Count) : m_Count(Count), m_Byte(Byte) { m_pChilds[0] = m_pChilds[1] = nullptr; }

		void ReadTable(FBitReader&, LNodeAllocator&);
		void WriteTable(FBitWriter&) const;
		void BuildTableBitCodes(FString pBitCodes[256], FString& rCurrent) const;

		static bool Compare(LHuffmanNode* const& pA, LHuffmanNode* const& pB, void*) { return pA->m_Count > pB->m_Count; }

		LHuffmanNode* m_pChilds[2];
		uint32 m_Count;
		uint8 m_Byte;
	};

	// ----------------------------------------------------------------
	// Class:		LNodeAllocator
	// Description:	For fast allocation during compression/decompression
	// ----------------------------------------------------------------
	struct LNodeAllocator
	{
		LNodeAllocator() : m_iNextNode(0) { }
		~LNodeAllocator() { }

		F_INLINE LHuffmanNode* Alloc() { return FPlacementNew<LHuffmanNode>(m_aNodes + m_iNextNode++); }
		F_INLINE LHuffmanNode* Alloc(uint8 Byte, uint32 Count) { return FPlacementNew(m_aNodes + m_iNextNode++, LHuffmanNode(Byte, Count)); }

		LHuffmanNode m_aNodes[256 + 255];
		int32 m_iNextNode;
	};

public:
	virtual bool Encode(FReader&, FWriter&) override;
	virtual bool Decode(FReader&, FWriter&) override;
};

// ----------------------------------------------------------------
// Class:		FCodec_MiniZ
// Description:	MiniZ compressor
// ----------------------------------------------------------------
class FCodec_MiniZ : public FCodec
{
	F_CLASS_DECLARE(FCodec_MiniZ, FCodec);

public:
	virtual bool Encode(FReader&, FWriter&) override;
	virtual bool Decode(FReader&, FWriter&) override;
};
