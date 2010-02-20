// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: codec.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/string.h>
#include "codec.h"

using namespace NFramework;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CCodecRLE
//
F_CLASS_REGISTER(CCodecRLE);

enum { RLE_LEAD = 5 };

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EncodeWriteRun
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCodecRLE::EncodeWriteRun(COutputStream &rOut, uint8 Byte, uint8 Count)
{
	for (int i = Min(Count, RLE_LEAD); i--;)
		rOut << Byte;

	if (Count >= RLE_LEAD)
		rOut << Count;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Encode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CCodecRLE::Encode(CInputStream &rIn, COutputStream &rOut)
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 Byte;
	uint8 PrevByte = 0;
	uint8 PrevCount = 0;

	while (!rIn.IsEOF())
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Decode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CCodecRLE::Decode(CInputStream &rIn, COutputStream &rOut)
{
	if (!rIn.IsReady() || !rOut.IsReady())
		return false;

	uint8 Byte;
	uint8 Count = 0;
	uint8 PrevByte = 0;

	while (!rIn.IsEOF())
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
// CCodecHuffman
//

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Encode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CCodecHuffman::Encode(CInputStream &rIn, COutputStream &rOut)
{
	int SavedPos = rIn.GetPosition();

	// Count byte frequencies
	uint32 ByteCounts[256] = { 0 };

	while (!rIn.IsEOF())
	{
		uint8 Byte = rIn.Read<uint8>();
		ByteCounts[Byte]++;
	}

	rIn.Seek(CInputStream::S_SET, SavedPos);

	// Create nodes
	TInplaceArray<SNode*, 256, true> Nodes;
	CString pBitCodes[256];

	for (int i = 0; i < 256; i++)
	{
		if (ByteCounts[i] > 0)
			Nodes.PushBack(FNew SNode(i, ByteCounts[i]));
	}

	if (Nodes.IsEmpty())
		return true;

	// Build compression table
	while (Nodes.GetSize() > 1)
	{
		Nodes.Sort(SNode::Compare);

		SNode *pNode = FNew SNode;

		pNode->m_Count = Nodes.GetLast()->m_Count;
		pNode->m_pChilds[0] = Nodes.GetLast();
		Nodes.PopBack();

		pNode->m_Count += Nodes.GetLast()->m_Count;
		pNode->m_pChilds[1] = Nodes.GetLast();
		Nodes.PopBack();

		Nodes.PushBack(pNode);
	}

	SNode *pRoot = Nodes[0];

	// Build bitcodes
	CString EmptyStr;
	pRoot->BuildBitCodes(pBitCodes, EmptyStr);

	// Write table
	CBitWriter BitWriter;
	pRoot->WriteTable(BitWriter);

	// Write bitstream
	while (!rIn.IsEOF())
	{
		uint8 Byte = rIn.Read<uint8>();
		const CString &BitCode = pBitCodes[Byte];
		int BitCodeLength = BitCode.GetLength();

		for (int i = 0; i < BitCodeLength; i++)
			BitWriter.WriteBit(BitCode[i]);
	}

	BitWriter.Flush(rOut, true);

	// Clean up
	for (int i = Nodes.GetSize(); i--;)
		delete Nodes[i];

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Decode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CCodecHuffman::Decode(CInputStream &rIn, COutputStream &rOut)
{
	SNode Root;
	SNode *pNode;

	CBitReader BitReader(rIn, rIn.Read<uint8>());
	if (BitReader.IsEOF())
		return true;

	Root.ReadTable(BitReader);

	do
	{
		for (pNode = &Root; pNode->m_pChilds[0]; pNode = pNode->m_pChilds[BitReader.ReadBit()]);
		rOut << pNode->m_Byte;
	}
	while (!BitReader.IsEOF());

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadTable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCodecHuffman::SNode::ReadTable(CBitReader &rBitReader)
{
	int bLeaf = rBitReader.ReadBit();

	if (!bLeaf)
	{
		m_pChilds[0] = FNew SNode;
		m_pChilds[1] = FNew SNode;
		m_pChilds[0]->ReadTable(rBitReader);
		m_pChilds[1]->ReadTable(rBitReader);
	}
	else
		m_Byte = rBitReader.ReadByte();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	WriteTable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCodecHuffman::SNode::WriteTable(CBitWriter &rBitWriter) const
{
	int bLeaf = m_pChilds[0] == 0x0;
	rBitWriter.WriteBit(bLeaf);

	if (!bLeaf)
	{
		m_pChilds[0]->WriteTable(rBitWriter);
		m_pChilds[1]->WriteTable(rBitWriter);
	}
	else
		rBitWriter.WriteByte(m_Byte);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildBitCodes
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CCodecHuffman::SNode::BuildBitCodes(CString pBitCodes[256], CString &rCurrent) const
{
	if (m_pChilds[0] == 0x0)
	{
		pBitCodes[m_Byte] = rCurrent;
		return;
	}

	// Left Node
	rCurrent += 0;
	m_pChilds[0]->BuildBitCodes(pBitCodes, rCurrent);

	// Right Node
	rCurrent.GetLast() = 1; // Replace 0 with 1
	m_pChilds[1]->BuildBitCodes(pBitCodes, rCurrent);
	rCurrent.PopBack();
}
