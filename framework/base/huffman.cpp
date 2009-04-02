// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: huffman.cpp
// Note: This code could need some serious string optimizations
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~


#include "list.h"
#include "memory.h"
#include "huffman.h"

using namespace NFramework;

namespace NFramework
{
	//
	// Huffman Encoder
	//
	class CHuffmanEncoder
	{
	public:
		//
		// Node
		//
		class CNode
		{
		public:
			CNode();
			CNode(int8, uint32);
			~CNode();

			void			ComputeBitStrings(CString aBitStrings[256], CString &rCurrentBitString);
			bool			operator < (const CNode &Node)	{ return m_Weight < Node.m_Weight; }

			int8			m_Char;
			uint32			m_Weight;

			CNode*			m_pLeftChild;
			CNode*			m_pRightChild;
		};

		CHuffmanEncoder();
		~CHuffmanEncoder();

		CString				Encode(const CString &);

	private:
		void				BuildTree();
		CString				BuildHeader(CString aBitStrings[256], uint8 JunkBits);

	private:
		TList<CNode*>		m_Forest;
	};

	//
	// Huffman Decoder
	//
	class CHuffmanDecoder
	{
		//
		// A binary tree for fast lookups
		//
		class CBinaryTree
		{
		public:
			CBinaryTree() : m_pLeft(0x0), m_pRight(0x0), m_bLeaf(false), m_Char(0) { }
			~CBinaryTree() { delete m_pLeft; delete m_pRight; }

			void Insert(const char *pStr, int8 Char)
			{
				int8 First = *pStr;

				if (!First)
				{
					m_Char = Char;
					m_bLeaf = true;
				}
				else if (First == '0')
				{
					if (!m_pLeft)
						m_pLeft = new CBinaryTree;

					m_pLeft->Insert(pStr + 1, Char);
				}
				else
				{
					if (!m_pRight)
						m_pRight = new CBinaryTree;

					m_pRight->Insert(pStr + 1, Char);
				}
			}

			CBinaryTree *m_pLeft;
			CBinaryTree *m_pRight;

			int8 m_Char;
			bool m_bLeaf;
		};

	public:
		CString Decode(const CString &);

	private:
		CBinaryTree m_Tree;
	};

	bool Cmp(CHuffmanEncoder::CNode *a, CHuffmanEncoder::CNode *b)
	{
		return a->m_Weight < b->m_Weight;
	}

	CString BitStringToByteString(CString &s)
	{
		//	=> 010101010101
		//	<= 01010101 01010000

		CString ByteString;

		int CurrentByte = 0;
		int CurrentBit	= -1;

		ByteString += 0;

		for (int i = 0; i < s.GetLength(); i++)
		{
			if (++CurrentBit > 7)
			{
				CurrentByte++;
				CurrentBit = 0;

				ByteString += (char)0;
			}

			if (s[i] == '1')
				SetBit(ByteString[CurrentByte], CurrentBit);
			else
				ClearBit(ByteString[CurrentByte], CurrentBit);
		}

		return ByteString;
	}

	CString ByteStringToBitString(CString &s, int32 Bits)
	{
		//	=> 01010101 0101000
		//	<= 010101010101

		CString BitString;
		int CurrentBit = 0;

		for (int i = 0; i < s.GetLength(); i++)
			for (int iBit = 0; iBit < 8; iBit++)
			{
				BitString += IsBitSet(s[i], iBit) ? '1' : '0';

				if (++CurrentBit >= Bits)
					return BitString;
			}

		return BitString;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CHuffmanEncoder::CNode::CNode()
{
	m_Char			= 0;
	m_Weight		= 0;
	m_pRightChild	= 0x0;
	m_pLeftChild	= 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CHuffmanEncoder::CNode::CNode(int8 Char, uint32 Count)
{
  	m_Char			= Char;
	m_Weight		= Count;
  	m_pRightChild	= 0x0;
	m_pLeftChild	= 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CHuffmanEncoder::CNode::~CNode()
{
	delete m_pLeftChild;
	delete m_pRightChild;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ComputeBitStrings
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHuffmanEncoder::CNode::ComputeBitStrings(CString aBitStrings[256], CString &rCurrentBitString)
{
	if (m_pLeftChild == 0x0 && m_pRightChild == 0x0)
	{
		if (rCurrentBitString.IsEmpty())
			aBitStrings[(uint8)m_Char] = "0"; // This happens only when there are one char in the string
		else
			aBitStrings[(uint8)m_Char] = rCurrentBitString;

		return;
	}

	// Left Node
	rCurrentBitString += '0';
	m_pLeftChild->ComputeBitStrings(aBitStrings, rCurrentBitString);

	// Right Node
	rCurrentBitString.GetLast() = '1'; // Replace '0' with '1'
	m_pRightChild->ComputeBitStrings(aBitStrings, rCurrentBitString);
	rCurrentBitString.PopBack();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CHuffmanEncoder::CHuffmanEncoder()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CHuffmanEncoder::~CHuffmanEncoder()
{
	for (TList<CNode*>::Iterator Iter = m_Forest.GetBegin(); Iter != m_Forest.GetEnd(); Iter++)
		delete *Iter;

	m_Forest.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildTree
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CHuffmanEncoder::BuildTree()
{
	// Combine nodes until there only are one left (a tree)
	int NumNodes = m_Forest.GetLength() - 1;

	while (NumNodes)
	{
		m_Forest.Sort(Cmp);

		CNode *pNode = new CNode;

		pNode->m_Weight = m_Forest.GetFirst()->m_Weight;
		pNode->m_pLeftChild = m_Forest.GetFirst();
		m_Forest.RemoveFirst();

		pNode->m_Weight += m_Forest.GetFirst()->m_Weight;
	 	pNode->m_pRightChild = m_Forest.GetFirst();
		m_Forest.RemoveFirst();

		m_Forest.InsertFirst(pNode);
		NumNodes--;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BuildHeader
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CString CHuffmanEncoder::BuildHeader(CString aBitStrings[256], uint8 JunkBits)
{
	CString Header;
	int NumChars = 0;

	Header += 0; // Will be replaced below when the value is known
	Header += JunkBits;

	for (int i = 0; i < 256; i++)
	{
		if (aBitStrings[i].GetLength())
		{
			Header += i;
			Header += (uint8)(aBitStrings[i].GetLength() - 1);
			Header += BitStringToByteString(aBitStrings[i]);
			NumChars++;
		}
	}

	Header[0] = (uint8)(NumChars - 1);

	return Header;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Encode
// Description: Encode a stream of bytes
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CString CHuffmanEncoder::Encode(const CString &Stream)
{
	if (Stream.IsEmpty())
		return "";

	CString BitString;
	CString ByteString;
	CString DummyEmptyString;
	CString aBitStrings[256];

	// Count each byte in the string
	uint32 aByteCounts[256] = { 0 };

	for (int i = 0; i < Stream.GetLength(); i++)
		aByteCounts[(uint8)Stream[i]]++;

	for (int i = 0; i < 256; i++)
	{
		if (aByteCounts[i] > 0)
			m_Forest.PushBack(new CNode(i, aByteCounts[i]));
	}

	// Combine the forest into one tree
	BuildTree();

	// Compute bit strings
	m_Forest.GetFirst()->ComputeBitStrings(aBitStrings, DummyEmptyString);

	for (int i = 0; i < Stream.GetLength(); i++)
		BitString += aBitStrings[(uint8)Stream[i]];

	ByteString = BitStringToByteString(BitString);

	return BuildHeader(aBitStrings, 8 * ByteString.GetLength() - BitString.GetLength()) + ByteString;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Decode
// Description: Decode an encoded stream
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CString CHuffmanDecoder::Decode(const CString &Stream)
{
	if (Stream.IsEmpty())
		return "";

	CString	FinalData;
	CBinaryTree *pNode = &m_Tree;

	uint8	JunkBits		= (uint8)Stream[1];
	uint16	NumCharacters	= (uint16)(uint8)Stream[0] + 1;
	uint32	CurrentByte		= 2;

	// Build Char List
	for (int i = 0; i < NumCharacters; i++)
	{
		int8 Char = Stream[CurrentByte++];

		uint32 BitStringLength = (uint8)Stream[CurrentByte++] + 1;
		uint32 BytesToScan = (BitStringLength + 7) >> 3;

		CString	ByteString;
		ByteString.SetLength(BytesToScan);

		for (uint32 j = 0; j < BytesToScan; j++)
			ByteString[j] = Stream[CurrentByte++];

		CString BitString = ByteStringToBitString(ByteString, BitStringLength);
		m_Tree.Insert(BitString.GetPointer(), Char);
	}

	uint32 NumBits = 8 * (Stream.GetLength() - CurrentByte) - JunkBits;
	int8 Byte, Bit;

	// Decode
	for (uint32 i = 0; i < NumBits; i++)
	{
		Byte = Stream[CurrentByte + (i >> 3)];
		Bit = (Byte >> (i&7)) & 1;

		if (!Bit)
			pNode = pNode->m_pLeft;
		else
			pNode = pNode->m_pRight;

		if (pNode->m_bLeaf)
		{
			FinalData += pNode->m_Char;
			pNode = &m_Tree;
		}
	}

	return FinalData;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	EncodeHuffmanString
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CString NFramework::EncodeHuffmanString(const CString &String)
{
	CHuffmanEncoder Encoder;

	return Encoder.Encode(String);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DecodeHuffmanString
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CString NFramework::DecodeHuffmanString(const CString &String)
{
	CHuffmanDecoder Decoder;

	return Decoder.Decode(String);
}
