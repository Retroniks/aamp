// ----------------------------------------------------------------
// File: blockstream.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/io/stream.h>

// ----------------------------------------------------------------
// Class:		FBlockReader
// Description:	Reads from source stream in buffered blocks
// ----------------------------------------------------------------
class FBlockReader : public FChainReader
{
public:
	// Construct with source reader
	FBlockReader(FReader&);
	// Destruct
	~FBlockReader();

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) override;
	// Seek
	virtual bool Seek(FSeekOrigin, fint Offset) override;

	// End of stream
	virtual bool IsEOF() const override;
	// Position in the stream
	virtual fint GetPosition() const override;

private:
	int32 m_BufferLeft;
	int8* m_pBuffer;
	int8* m_pBufferEnd;
};

// ----------------------------------------------------------------
// Class:		FBlockWriter
// Description:	Writes in buffered blocks
// ----------------------------------------------------------------
class FBlockWriter : public FChainWriter
{
public:
	// Construct with destination writer
	FBlockWriter(FWriter&);
	// Destruct
	~FBlockWriter();

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) override;
	// Seek
	virtual void Seek(FSeekOrigin, fint Offset) override;
	// Flush data
	virtual void Flush() override;

	// Position in the stream
	virtual fint GetPosition() const override;

private:
	void InternalFlush();

	int32 m_BufferPos;
	int8* m_pBuffer;
};
