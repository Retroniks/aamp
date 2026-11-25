// ----------------------------------------------------------------
// File: bitstream.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/io/stream.h>

// ----------------------------------------------------------------
// Class:		FBitReader
// Description:	N/A
// ----------------------------------------------------------------
class FBitReader final : public FChainReader
{
public:
	// nTrailBits is the number of unused bits at end of the last byte
	FBitReader(FReader& rStream, uint8 nTrailBits);
	// Default destructor
	~FBitReader() = default;

	// Read one bit (returns 0 or 1)
	int ReadBit();
	// Read one byte (8 bits)
	uint8 ReadByte();

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) override final;

	// End of stream
	virtual bool IsEOF() const override final;
	// Position in the stream
	virtual fint GetPosition() const override final;

private:
	uint8 m_Byte;
	uint8 m_iBit;
	uint8 m_nTrailBits;
};

// ----------------------------------------------------------------
// Class:		FBitWriter
// Description:	N/A
// ----------------------------------------------------------------
class FBitWriter final : public FWriter
{
public:
	// Write one bit
	void WriteBit(int Bit);
	// Write one byte (8 bits)
	void WriteByte(uint8 Byte);
	// Flush to writer, optionally prefixed with a trail-bits count byte
	void Flush(FWriter&, bool bWriteTrailBits);

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) override final;
	// Flush data
	virtual void Flush() override final { }

	// Ready to use
	virtual bool IsReady() const override final { return true; }
	// Position in the stream
	virtual fint GetPosition() const override final { return m_Bytes.GetNum(); }

private:
	FArray<uint8> m_Bytes;
	uint8 m_iBit = 8;
};
