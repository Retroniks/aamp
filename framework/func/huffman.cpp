// ----------------------------------------------------------------
// File: huffman.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include <framework/base/memory.h>
#include <framework/func/vector.h>
#include <framework/func/list.h>
#include "huffman.h"

using namespace NFramework;

namespace
{
	//
	// Huffman Encoder
	//
	class CHuffmanEncoder
	{
		//
		// Character
		//
		class CCharacter
		{
		public:
			CCharacter() { }
			CCharacter(int8 Char, const CString &BitString) : m_Char(Char), m_BitString(BitString) { }

			int8	m_Char;
			CString	m_BitString;
		};

		//
		// Byte
		//
		class CByte
		{
		public:
			CByte() { }
			CByte(int8 Char) : m_Char(Char), m_Frequency(1) { }
			CByte(int8 Char, uint32 Frequency) : m_Char(Char), m_Frequency(Frequency) { }

			int8					m_Char;
			uint32					m_Frequency;
		};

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

			void					ComputeBitStrings(TVector<CCharacter> &);
			bool					operator < (const CNode &Node)	{ return m_Weight < Node.m_Weight; }

			int8					m_Char;
			uint32					m_Weight;

			CString					m_BitString;

			CNode*					m_pLeftChild;
			CNode*					m_pRightChild;
		};

		CHuffmanEncoder();
		~CHuffmanEncoder();

		CString						Encode(const CString &);

	private:
		friend bool					CompareFunc(const CHuffmanEncoder::CNode *, const CHuffmanEncoder::CNode *);

		void						Clear();
		void						BuildTree();
		CString						BuildHeader(uint8);

		TVector<CByte>				Read(const CString &);
		void						SortRootNodes();

		TVector<CCharacter>			m_UniqueCharacters;
		TList<CNode*>				m_Forest;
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
			CBinaryTree() : m_pLeft(0x0), m_pRight(0x0), m_Leaf(false), m_Char(0) { }
			~CBinaryTree() { delete m_pLeft; delete m_pRight; }

			void Insert(const int8 *pStr, int8 Char)
			{
				int8 First = *pStr;

				if (!First)
				{
					m_Char = Char;
					m_Leaf = true;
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
			bool m_Leaf;
		};

	public:
		CString						Decode(const CString &);

	private:
		CBinaryTree					m_Tree;
	};

	//
	bool Cmp(CHuffmanEncoder::CNode *a, CHuffmanEncoder::CNode *b)
	{
		return a->m_Weight < b->m_Weight;
	}
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CHuffmanEncoder::CNode::CNode()
{
	m_Char			= 0;
	m_Weight		= 0;
	m_pRightChild	= NULL;
	m_pLeftChild	= NULL;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CHuffmanEncoder::CNode::CNode(int8 Char, uint32 Frequency)
{
  	m_Char			= Char;
	m_Weight		= Frequency;
  	m_pRightChild	= NULL;
	m_pLeftChild	= NULL;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CHuffmanEncoder::CNode::~CNode()
{
	delete m_pLeftChild;
	delete m_pRightChild;
}

// ----------------------------------------------------------------
// Name:		ComputeBitStrings
// Description: None
// ----------------------------------------------------------------
void CHuffmanEncoder::CNode::ComputeBitStrings(TVector<CCharacter> &BitStrings)
{
	if (m_pLeftChild == NULL && m_pRightChild == NULL)
	{
		BitStrings.InsertLast(CCharacter(m_Char, m_BitString));
		return;
	}

	m_pLeftChild->m_BitString = m_BitString + "0";
	m_pLeftChild->ComputeBitStrings(BitStrings);
	m_pRightChild->m_BitString = m_BitString + "1";
	m_pRightChild->ComputeBitStrings(BitStrings);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CHuffmanEncoder::CHuffmanEncoder()
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CHuffmanEncoder::~CHuffmanEncoder()
{
	Clear();
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
void CHuffmanEncoder::Clear()
{
	for (TList<CNode*>::Iterator Iter = m_Forest.Begin(); Iter != m_Forest.End(); Iter++)
		delete *Iter;

	m_Forest.Clear();
	m_UniqueCharacters.Clear();
}

// ----------------------------------------------------------------
// Name:		Read
// Description: None
// ----------------------------------------------------------------
TVector<CHuffmanEncoder::CByte> CHuffmanEncoder::Read(const CString &Stream)
{
	TVector<CByte> ByteList;
	uint32 aByteFrequency[256] = { 0 };

	for (int i = 0; i < Stream.Length(); i++)
		aByteFrequency[(uint8)Stream[i]]++;

	for (int i = 0; i < 256; i++)
		if (aByteFrequency[i] > 0)
			ByteList.InsertLast(CByte(i, aByteFrequency[i]));

	return ByteList;
}

// ----------------------------------------------------------------
// Name:		BuildTree
// Description: None
// ----------------------------------------------------------------
void CHuffmanEncoder::BuildTree()
{
	// Combine nodes
	int NumNodes = m_Forest.Length() - 1;

	while (NumNodes)
	{
		m_Forest.Sort(Cmp);

		CNode *pNode = new CNode;

		pNode->m_Weight = m_Forest.First()->m_Weight;
		pNode->m_pLeftChild = m_Forest.First();
		m_Forest.EraseFirst();

		pNode->m_Weight += m_Forest.First()->m_Weight;
	 	pNode->m_pRightChild = m_Forest.First();
		m_Forest.EraseFirst();

		m_Forest.InsertFirst(pNode);
		NumNodes--;
	}
}

// ----------------------------------------------------------------
// Name:		BuildHeader
// Description: None
// ----------------------------------------------------------------
CString CHuffmanEncoder::BuildHeader(uint8 JunkBits)
{
	CString Header;

	Header += (uint8)m_UniqueCharacters.Length() - 1;
	Header += JunkBits;

	for (int i = 0; i < m_UniqueCharacters.Length(); i++)
	{
		Header += m_UniqueCharacters[i].m_Char;
		Header += (uint8)m_UniqueCharacters[i].m_BitString.Length() - 1;
		Header += m_UniqueCharacters[i].m_BitString.BitStringToByteString();
	}

	return Header;
}

// ----------------------------------------------------------------
// Name:		Encode
// Description: Encode a stream of bytes
// Fix:			Need major speed optimizations
// ----------------------------------------------------------------
CString CHuffmanEncoder::Encode(const CString &Stream)
{
	if (Stream.Length() == 0)
		return "";

	TVector<CByte> ByteList;
	CString BitString;
	CString ByteString;

	// Clear
	Clear();

	// Read all bytes in the stream
	ByteList = Read(Stream);

	// Build the forest
	for (int i = 0; i < ByteList.Length(); i++)
		m_Forest.InsertLast(new CNode(ByteList[i].m_Char, ByteList[i].m_Frequency));

	// Combine the forest into one tree
	BuildTree();

	// Compute bit strings
	m_Forest.First()->ComputeBitStrings(m_UniqueCharacters);

	for (int i = 0; i < Stream.Length(); i++)
		for (int j = 0; j < m_UniqueCharacters.Length(); j++)
			if (Stream[i] == m_UniqueCharacters[j].m_Char)
			{
				BitString += m_UniqueCharacters[j].m_BitString;
				break;
			}

	ByteString = BitString.BitStringToByteString();

	return BuildHeader(8 * ByteString.Length() - BitString.Length()) + ByteString;
}

// ----------------------------------------------------------------
// Name:		Decode
// Description: Decode an encoded stream
// Fix:			Need major speed optimizations
// ----------------------------------------------------------------
CString CHuffmanDecoder::Decode(const CString &Stream)
{
	if (Stream.Length() == 0)
		return "";

	CString	FinalData;
	CBinaryTree *pNode = &m_Tree;

	uint16	NumCharacters	= (uint16)(uint8)Stream[0] + 1;
	uint8	JunkBits		= (uint8)Stream[1];
	uint32	CurrentByte		= 2;

	// Build Char List
	for (int i = 0; i < NumCharacters; i++)
	{
		int8 Char = Stream[CurrentByte++];

		uint32 BitStringLength = (uint8)Stream[CurrentByte++] + 1;
		uint32 BytesToScan = (BitStringLength + 7) >> 3;

		CString	ByteString;
		ByteString.SetLength(BytesToScan);

		for (int j = 0; j < BytesToScan; j++)
			ByteString[j] = Stream[CurrentByte++];

		CString BitString = ByteString.ByteStringToBitString(BitStringLength);
		m_Tree.Insert(BitString.CStr(), Char);
	}

	uint32 NumBits = 8*(Stream.Length() - CurrentByte) - JunkBits;
	int8 Byte, Bit;

	// Decode
	for (uint32 i = 0; i < NumBits; i++)
	{
		Byte = Stream[CurrentByte + (i >> 3)];
		Bit = (Byte >> (i & 7)) & 1;

		if (!Bit)
            pNode = pNode->m_pLeft;
        else
            pNode = pNode->m_pRight;

		if (pNode->m_Leaf)
        {
			FinalData += pNode->m_Char;
            pNode = &m_Tree;
        }
	}

	return FinalData;
}

// ----------------------------------------------------------------
// Name:		EncodeHuffmanString
// Description: None
// ----------------------------------------------------------------
CString NFramework::EncodeHuffmanString(const CString &String)
{
	CHuffmanEncoder Encoder;

	return Encoder.Encode(String);
}

// ----------------------------------------------------------------
// Name:		DecodeHuffmanString
// Description: None
// ----------------------------------------------------------------
CString NFramework::DecodeHuffmanString(const CString &String)
{
	CHuffmanDecoder Decoder;

	return Decoder.Decode(String);
}
