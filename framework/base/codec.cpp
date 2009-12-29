// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: codec.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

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
	for (int i = 0; i < 256; i++)
	{
		if (ByteCounts[i] > 0)
			m_Nodes.PushBack(new SNode(i, ByteCounts[i]));
	}

	// Build compression table
	while (m_Nodes.GetSize() > 1)
	{
		m_Nodes.Sort(SNode::Compare);

		SNode *pNode = new SNode;

		pNode->m_Count = m_Nodes.GetLast()->m_Count;
		pNode->m_pChilds[0] = m_Nodes.GetLast();
		m_Nodes.PopBack();

		pNode->m_Count += m_Nodes.GetFirst()->m_Count;
		pNode->m_pChilds[1] = m_Nodes.GetLast();
		m_Nodes.PopBack();

		m_Nodes.PushBack(pNode);
	}

	// Clean up
	for (int i = m_Nodes.GetSize(); i--;)
		delete m_Nodes[i];

	m_Nodes.ClearAndDeallocate();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Decode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CCodecHuffman::Decode(CInputStream &, COutputStream &)
{
	return false;
}
