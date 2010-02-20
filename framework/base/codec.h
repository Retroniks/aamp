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

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCodec
	// Description: Coder/decoder base class
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCodec : public CClass
	{
		F_CLASS_DECLARE(CCodec, CClass);

	public:
		virtual bool Encode(CInputStream &, COutputStream &) pure;
		virtual bool Decode(CInputStream &, COutputStream &) pure;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCodecRLE
	// Description: Run-length compressor
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCodecRLE : public CCodec
	{
		F_CLASS_DECLARE(CCodecRLE, CCodec);

	public:
		virtual bool Encode(CInputStream &, COutputStream &);
		virtual bool Decode(CInputStream &, COutputStream &);

	private:
		void EncodeWriteRun(COutputStream &, uint8 Byte, uint8 Count);
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CCodecHuffman
	// Description: Huffman compressor
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CCodecHuffman : public CCodec
	{
		F_CLASS_DECLARE(CCodecHuffman, CCodec);

		struct SNode
		{
			SNode() : m_Byte(0), m_Count(0) { m_pChilds[0] = m_pChilds[1] = 0x0; }
			SNode(uint8 Byte, uint32 Count) : m_Byte(Byte), m_Count(Count) { m_pChilds[0] = m_pChilds[1] = 0x0; }
			~SNode() { delete m_pChilds[0]; delete m_pChilds[1]; }

			void ReadTable(CBitReader &);
			void WriteTable(CBitWriter &) const;
			void BuildBitCodes(CString pBitCodes[256], CString &rCurrent) const;

			static bool Compare(SNode* const &pA, SNode* const &pB, void *) { return pA->m_Count > pB->m_Count; }

			SNode* m_pChilds[2];
			uint32 m_Count;
			uint8 m_Byte;
		};

	public:
		virtual bool Encode(CInputStream &, COutputStream &);
		virtual bool Decode(CInputStream &, COutputStream &);
	};
}

#endif
