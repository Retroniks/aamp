// ----------------------------------------------------------------
// File: huffman.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <cmath>

#include <framework/base/memory.h>
#include "vector.h"
#include "list.h"
#include "map.h"
#include "huffman.h"

using namespace NFramework;

namespace
{
	//
	// CCharacter
	//
	class CCharacter
	{
	public:
		CCharacter() { }
		CCharacter(int8 Char, const CString &BitString) : m_Char(Char), m_BitString(BitString) { }

		int8						m_Char;
		CString						m_BitString;
	};

	//
	// CHuffmanEncoder
	//
	class CHuffmanEncoder
	{
		//
		// CByte
		//
		class CByte
		{
		public:
			CByte() { }
			CByte(int8 Char) : m_Char(Char), m_Frequency(1) { }

			int8					m_Char;
			uint32					m_Frequency;
		};

	public:
		//
		// CNode
		//
		class CNode
		{
		public:
			CNode();
			CNode(int8, uint32);
			~CNode();

			void					ComputeBitStrings(TVector<CCharacter> &);

			int8					m_Char;
			uint32					m_Weight;

			CString					m_BitString;

			CNode*					m_pLeftChild;
			CNode*					m_pRightChild;

			bool operator < (const CNode &Node)
			{
				return m_Weight < Node.m_Weight;
			}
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
	// CHuffmanDecoder
	//
	class CHuffmanDecoder
	{
	public:
		CString						Decode(const CString &);

	private:
		TVector<CCharacter>			m_UniqueCharacters;
//		TMap<const int8*,int8>		m_UniqueCharacters;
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

	for (int i = 0; i < Stream.Length(); i++)
	{
		bool Found = false;

		for (int j = 0; j < ByteList.Length(); j++)
			if (Stream[i] == ByteList[j].m_Char)
			{
				ByteList[j].m_Frequency++;
				Found = true;
				break;
			}

			if (!Found)
				ByteList.InsertLast(CByte(Stream[i]));
	}

	return ByteList;
}

// ----------------------------------------------------------------
// Name:		BuildTree
// Description: None
// ----------------------------------------------------------------
void CHuffmanEncoder::BuildTree()
{
	// Combine nodes
	while (m_Forest.Length() > 1)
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
	}
}

// ----------------------------------------------------------------
// Name:		BuildHeader
// Description: None
// ----------------------------------------------------------------
CString CHuffmanEncoder::BuildHeader(uint8 BitDiff)
{
	CString Header;

	Header += (uint8)m_UniqueCharacters.Length() - 1;
	Header += BitDiff;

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

	return BuildHeader(8 * (int)ByteString.Length() - (int)BitString.Length()) + ByteString;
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
	CString	ByteString;
	CString	BitString;
	CString	BitWord;

	uint16	NumCharacters	= (uint16)(uint8)Stream[0] + 1;
	uint8	BitDiff			= (uint8)Stream[1];
	uint32	CurrentByte		= 2;

	m_UniqueCharacters.SetLength(NumCharacters);

	for (int i = 0; i < NumCharacters; i++)
	{
		m_UniqueCharacters[i].m_Char = Stream[CurrentByte++];
//		int8 Char = Stream[CurrentByte++];

		uint32 BitStringLength = (uint32)(uint8)Stream[CurrentByte++] + 1;
		uint32 BytesToScan = (int)std::ceil(BitStringLength / 8.0);

		ByteString.SetLength(BytesToScan);

		for (int j = 0; j < BytesToScan; j++)
			ByteString[j] = Stream[CurrentByte++];

		m_UniqueCharacters[i].m_BitString = ByteString.ByteStringToBitString(BitStringLength);
//		m_UniqueCharacters.Insert(ByteString.ByteStringToBitString(BitStringLength).CStr(),Char);
	}

	ByteString = "";

	while (CurrentByte < Stream.Length())
		ByteString += Stream[CurrentByte++];

	BitString = ByteString.ByteStringToBitString(8 * ByteString.Length() - BitDiff);

	for (int i = 0; i < BitString.Length(); i++)
	{
		BitWord += BitString[i];

		for (int j = 0; j < m_UniqueCharacters.Length(); j++)
			if (m_UniqueCharacters[j].m_BitString == BitWord)
			{
				BitWord = "";
				FinalData += m_UniqueCharacters[j].m_Char;
				break;
			}
		/*
		try
		{
			FinalData += m_UniqueCharacters[BitWord.CStr()];
			BitWord = "";
		}
		catch (EExceptions)
		{
			continue;
		}
		*/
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

/*
#include <iostream>
#include <fstream>
#include <sstream>

// ----------------------------------------------------------------
// Name:		PrintHelp
// Description: None
// ----------------------------------------------------------------
void PrintHelp()
{
	std::cout << "Huffman Encoder/Decoder, written by Markus Buretorp.\n\n";
	std::cout << "Usage: huffman -e <in file> <out file>, to encode a file\n";
	std::cout << "       huffman -d <in file> <out file>, to decode a file\n\n";
}

// ----------------------------------------------------------------
// Name:		main
// Description: Params: <in file> <out file>
// ----------------------------------------------------------------
int main(int _NumArgs,const char **_pArgs)
{
	if (_NumArgs != 4)
	{
		PrintHelp();
		return 1;
	}

	std::ifstream hInile;
	std::ofstream hOutFile;
	CString FileData;

	// Encode
	if (CString(_pArgs[1]) == "-e")
	{
		CHuffmanEncoder Encoder;

		hInFile.open(_pArgs[2],std::ios_base::binary);
		hOutFile.open(_pArgs[3],std::ios_base::binary);

		if (!hInFile.is_open() || !hOutFile.is_open())
		{
			std::cout << "Error: Can't open file.\n";
			return 1;
		}

		SStream << hInFile.rdbuf();

		CString NewData = Encoder.Encode(SStream.str());

		for (CString::const_iterator Iter = NewData.begin(); Iter != NewData.end(); Iter++)
			hOutFile.put(*Iter);
	}
	// Decode
	else if (CString(_pArgs[1]) == "-d")
	{
		CHuffmanDecoder Decoder;

		hInFile.open(_pArgs[2],std::ios_base::binary);
		hOutFile.open(_pArgs[3],std::ios_base::binary);

		if (!hInFile.is_open() || !hOutFile.is_open())
		{
			std::cout << "Error: Can't open file.\n";
			return 1;
		}

		SStream << hInFile.rdbuf();

		CString NewData = Decoder.Decode(SStream.str());

		for (CString::const_iterator Iter = NewData.begin(); Iter != NewData.end(); Iter++)
			hOutFile.put(*Iter);
	}
	else
	{
		PrintHelp();
		return 1;
	}

	return 0;
}
*/
