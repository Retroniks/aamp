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

//
//
//
namespace
{


	//
	// CCharacter
	//
	class CCharacter
	{
	public:
		CCharacter() { }
		CCharacter(int8 _Char,const CString &_BitString) : m_Char(_Char), m_BitString(_BitString) { }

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
			CByte(int8 _Char) : m_Char(_Char), m_Frequency(1) { }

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
			CNode(int8,uint32);
			~CNode();

			void					ComputeBitStrings(TVector<CCharacter> &_);

			int8					m_Char;
			uint32					m_Weight;

			CString					m_BitString;

			CNode*					m_pLeftChild;
			CNode*					m_pRightChild;

			bool operator < (const CNode &_Node)
			{
				return m_Weight < _Node.m_Weight;
			}
		};

		CHuffmanEncoder();
		~CHuffmanEncoder();

		CString						Encode(const CString &);

	private:
		friend bool					CompareFunc(const CHuffmanEncoder::CNode *,const CHuffmanEncoder::CNode *);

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
//		TVector<CCharacter>			m_UniqueCharacters;
		TMap<const int8*,int8>		m_UniqueCharacters;
	};

	//
	bool Cmp(CHuffmanEncoder::CNode *_pA,CHuffmanEncoder::CNode *_pB)
	{
		return _pA->m_Weight < _pB->m_Weight;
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
CHuffmanEncoder::CNode::CNode(int8 _Char,uint32 _Frequency)
{
  	m_Char			= _Char;
	m_Weight		= _Frequency;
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
void CHuffmanEncoder::CNode::ComputeBitStrings(TVector<CCharacter> &_BitStrings)
{
	if (m_pLeftChild == NULL && m_pRightChild == NULL)
	{
		_BitStrings.InsertLast(CCharacter(m_Char,m_BitString));
		return;
	}

	m_pLeftChild->m_BitString = m_BitString + "0";
	m_pLeftChild->ComputeBitStrings(_BitStrings);
	m_pRightChild->m_BitString = m_BitString + "1";
	m_pRightChild->ComputeBitStrings(_BitStrings);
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
TVector<CHuffmanEncoder::CByte> CHuffmanEncoder::Read(const CString &_Stream)
{
	TVector<CByte> ByteList;

	for (int i = 0; i < (int)_Stream.Length(); i++)
	{
		bool Found = false;

		for (int j = 0; j < (int)ByteList.Length(); j++)
			if (_Stream[i] == ByteList[j].m_Char)
			{
				ByteList[j].m_Frequency++;
				Found = true;
				break;
			}

			if (!Found)
				ByteList.InsertLast(CByte(_Stream[i]));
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
CString CHuffmanEncoder::BuildHeader(uint8 _BitDiff)
{
	CString Header;

	Header += (uint8)m_UniqueCharacters.Length() - 1;
	Header += _BitDiff;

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
// Fix:			· Need major speed optimizations
// ----------------------------------------------------------------
CString CHuffmanEncoder::Encode(const CString &_Stream)
{
	if (_Stream.Length() == 0)
		return "";

	TVector<CByte> ByteList;
	CString BitString;
	CString ByteString;

	// Clear
	Clear();

	// Read all bytes in the stream
	ByteList = Read(_Stream);

	// Build the forest
	for (int i = 0; i < ByteList.Length(); i++)
		m_Forest.InsertLast(new CNode(ByteList[i].m_Char,ByteList[i].m_Frequency));

	// Combine the forest into one tree
	BuildTree();

	// Compute bit strings
	m_Forest.First()->ComputeBitStrings(m_UniqueCharacters);

	for (int i = 0; i < _Stream.Length(); i++)
		for (int j = 0; j < m_UniqueCharacters.Length(); j++)
			if (_Stream[i] == m_UniqueCharacters[j].m_Char)
			{
				BitString += m_UniqueCharacters[j].m_BitString;
				break;
			}

	ByteString = BitString.BitStringToByteString();

//	NFoo::NLog::WriteF("Encoder: BitString: %s\n",BitString.CStr());

	return BuildHeader(8 * (int)ByteString.Length() - (int)BitString.Length()) + ByteString;
}

// ----------------------------------------------------------------
// Name:		Decode
// Description: Decode an encoded stream
// Fix:			· Need major speed optimizations
// ----------------------------------------------------------------
CString CHuffmanDecoder::Decode(const CString &_Stream)
{
	if (_Stream.Length() == 0)
		return "";

	CString	FinalData;
	CString	ByteString;
	CString	BitString;
	CString	BitWord;

	uint16	NumCharacters	= (uint16)(uint8)_Stream[0] + 1;
	uint8	BitDiff			= (uint8)_Stream[1];
	uint32	CurrentByte		= 2;

//	m_UniqueCharacters.SetLength(NumCharacters);

	for (int i = 0; i < NumCharacters; i++)
	{
//		m_UniqueCharacters[i].m_Char = _Stream[CurrentByte++];
		int8 Char = _Stream[CurrentByte++];

		uint32 BitStringLength = (uint32)(uint8)_Stream[CurrentByte++] + 1;
		uint32 BytesToScan = (int)std::ceil(BitStringLength / 8.0);

		ByteString.SetLength(BytesToScan);

		for (int j = 0; j < BytesToScan; j++)
			ByteString[j] = _Stream[CurrentByte++];

//		m_UniqueCharacters[i].m_BitString = ByteString.ByteStringToBitString(BitStringLength);
		m_UniqueCharacters.Insert(ByteString.ByteStringToBitString(BitStringLength).CStr(),Char);
	}

	ByteString = "";

	while (CurrentByte < _Stream.Length())
		ByteString += _Stream[CurrentByte++];

	BitString = ByteString.ByteStringToBitString(8 * ByteString.Length() - BitDiff);

	for (int i = 0; i < BitString.Length(); i++)
	{
		BitWord += BitString[i];

		/*
		for (int j = 0; j < m_UniqueCharacters.Length(); j++)
			if (m_UniqueCharacters[j].m_BitString == BitWord)
			{
				BitWord = "";
				FinalData += m_UniqueCharacters[j].m_Char;
				break;
			}
		*/
		try
		{
			FinalData += m_UniqueCharacters[BitWord.CStr()];
			BitWord = "";
		}
		catch (EExceptions)
		{
			continue;
		}
	}

	return FinalData;
}

// ----------------------------------------------------------------
// Name:		Huffman_Encode
// Description: None
// ----------------------------------------------------------------
CString Huffman_Encode(const CString &_String)
{
	CHuffmanEncoder Encoder;

	return Encoder.Encode(_String);
}

// ----------------------------------------------------------------
// Name:		Huffman_Decode
// Description: None
// ----------------------------------------------------------------
CString Huffman_Decode(const CString &_String)
{
	CHuffmanDecoder Decoder;

	return Decoder.Decode(_String);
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
