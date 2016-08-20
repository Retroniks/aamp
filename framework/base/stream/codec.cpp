// ----------------------------------------------------------------
// File: codec.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include "codec.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FCodec_RLE
//
F_CLASS_REGISTER(FCodec_RLE);

const uint8 RLE_LEAD = 5;

// ----------------------------------------------------------------
// Function:	EncodeWriteRun
// Description: N/A
// ----------------------------------------------------------------
void FCodec_RLE::EncodeWriteRun(FOutputStream& rOut, uint8 Byte, uint8 Count)
{
	for (int i = FMin(Count, RLE_LEAD); i--;)
		rOut << Byte;

	if (Count >= RLE_LEAD)
		rOut << Count;
}

// ----------------------------------------------------------------
// Function:	Encode
// Description: N/A
// ----------------------------------------------------------------
bool FCodec_RLE::Encode(FInputStream& rIn, FOutputStream& rOut, int nBytes)
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 Byte;
	uint8 PrevByte = 0;
	uint8 PrevCount = 0;

	for (int i = 0; i < nBytes; i++)
	{
		rIn >> Byte;

		if (Byte != PrevByte || PrevCount == 255)
		{
			EncodeWriteRun(rOut, PrevByte, PrevCount);
			PrevByte = Byte;
			PrevCount = 0;
		}

		PrevCount++;
	}

	EncodeWriteRun(rOut, PrevByte, PrevCount);

	return true;
}

// ----------------------------------------------------------------
// Function:	Decode
// Description: N/A
// ----------------------------------------------------------------
bool FCodec_RLE::Decode(FInputStream& rIn, FOutputStream& rOut, int nBytes)
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 Byte;
	uint8 Count = 0;
	uint8 PrevByte = 0;

	for (int i = 0; i < nBytes; i++)
	{
		rIn >> Byte;
		rOut << Byte;

		if (Byte != PrevByte)
		{
			PrevByte = Byte;
			Count = 1;
		}
		else if (++Count == RLE_LEAD)
		{
			rIn >> Count;
			F_ASSERT(Count >= RLE_LEAD);

			while (Count-- > RLE_LEAD)
				rOut << Byte;

			Count = 0;
		}
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FCodec_Huffman
//

// ----------------------------------------------------------------
// Function:	Encode
// Description: N/A
// ----------------------------------------------------------------
bool FCodec_Huffman::Encode(FInputStream& rIn, FOutputStream& rOut, int nBytes)
{
	// Count byte frequencies
	uint32 ByteCounts[256] = { 0 };

	for (int i = 0; i < nBytes; i++)
	{
		uint8 Byte;
		rIn.Read(Byte);
		ByteCounts[Byte]++;
	}

	rIn.Seek(F_SEEK_CURRENT, -nBytes);

	// Create nodes
	LNodeAllocator NodeAllocator;
	FArrayInplacePOD<LHuffmanNode*, 256, false> Nodes;

	for (int i = 0; i < 256; i++)
	{
		if (ByteCounts[i] > 0)
			Nodes.PushBack(NodeAllocator.Alloc(i, ByteCounts[i]));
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
	while (nBytes--)
	{
		uint8 Byte;
		rIn.Read(Byte);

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
// Description: N/A
// ----------------------------------------------------------------
bool FCodec_Huffman::Decode(FInputStream& rIn, FOutputStream& rOut, int nBytes)
{
	uint8 nTrailBits;
	rIn.Read(nTrailBits);

	FBitReader BitReader(rIn, nTrailBits);
	if (nBytes == 0)
		return true;

	LHuffmanNode* pNode;
	LNodeAllocator NodeAllocator;

	LHuffmanNode Root;
	Root.ReadTable(BitReader, NodeAllocator);

	while (BitReader.GetPosition() < nBytes)
	{
		for (pNode = &Root; pNode->m_pChilds[0]; pNode = pNode->m_pChilds[BitReader.ReadBit()]);
		rOut << pNode->m_Byte;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ReadTable
// Description: N/A
// ----------------------------------------------------------------
void FCodec_Huffman::LHuffmanNode::ReadTable(FBitReader& rBitReader, LNodeAllocator& rNodeAllocator)
{
	int bLeaf = rBitReader.ReadBit();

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
// Description: N/A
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
// Description: N/A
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
