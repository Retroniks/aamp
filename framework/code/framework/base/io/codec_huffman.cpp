// ----------------------------------------------------------------
// File: codec_huffman.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/serialize.h>
#include <framework/base/container/string.h>
#include "codec_huffman.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FCodec_Huffman
//
F_CLASS_REGISTER(FCodec_Huffman);

// ----------------------------------------------------------------
// Function:	Encode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_Huffman::Encode(FReader& rIn, FWriter& rOut)
{
	const fint SavedPos = rIn.GetPosition();
	const int64 OriginalSize = rIn.GetSize() - SavedPos;
	rOut << OriginalSize;

	// Count byte frequencies
	uint32 ByteCounts[256] = { 0 };

	while (!rIn.IsEOF())
	{
		uint8 Byte;
		rIn.ReadNE(Byte);
		ByteCounts[Byte]++;
	}

	rIn.Seek(FSeekOrigin::BEGIN, SavedPos);

	// Create nodes
	LNodeAllocator NodeAllocator;
	FArrayInplace<LHuffmanNode*, 256> Nodes;

	for (int i = 0; i < 256; i++)
	{
		if (ByteCounts[i] > 0)
			Nodes.PushBack(NodeAllocator.Alloc(uint8(i), ByteCounts[i]));
	}

	if (Nodes.IsEmpty())
		return true;

	// Build compression table
	while (Nodes.GetNum() > 1)
	{
		Nodes.Sort(LHuffmanNode::Compare);

		LHuffmanNode* pNode = NodeAllocator.Alloc();

		pNode->m_Count = Nodes.GetLast()->m_Count;
		pNode->m_pChilds[0] = Nodes.GetLast();
		Nodes.PopBack();

		pNode->m_Count += Nodes.GetLast()->m_Count;
		pNode->m_pChilds[1] = Nodes.GetLast();
		Nodes.PopBack();

		Nodes.PushBack(pNode);
	}

	// Build table bitcodes
	FString EmptyStr;
	FString* pBitCodes = new FString [256];

	LHuffmanNode* pRoot = Nodes[0];
	pRoot->BuildTableBitCodes(pBitCodes, EmptyStr);

	// Write table
	FBitWriter BitWriter;
	pRoot->WriteTable(BitWriter);

	// Write bitstream
	while (!rIn.IsEOF())
	{
		uint8 Byte;
		rIn.ReadNE(Byte);

		const FString& BitCode = pBitCodes[Byte];
		const int BitCodeLength = BitCode.GetLength();

		for (int i = 0; i < BitCodeLength; i++)
			BitWriter.WriteBit(BitCode[i]);
	}

	BitWriter.Flush(rOut, true);

	delete [] pBitCodes;

	return true;
}

// ----------------------------------------------------------------
// Function:	Decode
// Description:	N/A
// ----------------------------------------------------------------
bool FCodec_Huffman::Decode(FReader& rIn, FWriter& rOut)
{
	int64 OriginalSize;
	rIn >> OriginalSize;
	if (OriginalSize == 0)
		return true;

	uint8 nTrailBits;
	rIn.ReadNE(nTrailBits);

	FBitReader BitReader(rIn, nTrailBits);
	if (BitReader.IsEOF())
		return true;

	LHuffmanNode* pNode;
	LNodeAllocator NodeAllocator;

	LHuffmanNode Root;
	Root.ReadTable(BitReader, NodeAllocator);

	if (Root.m_pChilds[0] == nullptr)
	{
		while (OriginalSize-- > 0)
			rOut << Root.m_Byte;

		return true;
	}

	while (OriginalSize-- > 0 && !BitReader.IsEOF())
	{
		for (pNode = &Root; pNode->m_pChilds[0]; pNode = pNode->m_pChilds[BitReader.ReadBit()]);
		rOut << pNode->m_Byte;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ReadTable
// Description:	N/A
// ----------------------------------------------------------------
void FCodec_Huffman::LHuffmanNode::ReadTable(FBitReader& rBitReader, LNodeAllocator& rNodeAllocator)
{
	const int bLeaf = rBitReader.ReadBit();

	if (!bLeaf)
	{
		m_pChilds[0] = rNodeAllocator.Alloc();
		m_pChilds[1] = rNodeAllocator.Alloc();
		m_pChilds[0]->ReadTable(rBitReader, rNodeAllocator);
		m_pChilds[1]->ReadTable(rBitReader, rNodeAllocator);
	}
	else
		m_Byte = rBitReader.ReadByte();
}

// ----------------------------------------------------------------
// Function:	WriteTable
// Description:	N/A
// ----------------------------------------------------------------
void FCodec_Huffman::LHuffmanNode::WriteTable(FBitWriter& rBitWriter) const
{
	const int bLeaf = m_pChilds[0] == nullptr;
	rBitWriter.WriteBit(bLeaf);

	if (!bLeaf)
	{
		m_pChilds[0]->WriteTable(rBitWriter);
		m_pChilds[1]->WriteTable(rBitWriter);
	}
	else
		rBitWriter.WriteByte(m_Byte);
}

// ----------------------------------------------------------------
// Function:	BuildTableBitCodes
// Description:	N/A
// ----------------------------------------------------------------
void FCodec_Huffman::LHuffmanNode::BuildTableBitCodes(FString BitCodes[256], FString& rCurrent) const
{
	if (m_pChilds[0] == nullptr)
	{
		BitCodes[m_Byte] = rCurrent;
		return;
	}

	// Left Node
	rCurrent += 0;
	m_pChilds[0]->BuildTableBitCodes(BitCodes, rCurrent);

	// Right Node
	rCurrent.GetLast() = 1; // Replace 0 with 1
	m_pChilds[1]->BuildTableBitCodes(BitCodes, rCurrent);
	rCurrent.PopBack();
}
