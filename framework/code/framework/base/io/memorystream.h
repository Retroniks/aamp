// ----------------------------------------------------------------
// File: memorystream.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/io/stream.h>

// ----------------------------------------------------------------
// Class:		FMemoryWriter
// Description:	N/A
// ----------------------------------------------------------------
class FMemoryWriter : public FWriter
{
public:
	// Clear the buffer and reset position
	void Clear();
	// Reserve buffer capacity
	void Reserve(int Size);

	// Pointer to the internal buffer
	const uint8* GetPtr() const { return m_Bytes.GetPtr(); }
	// Size of the written data in bytes
	fint GetSize() const { return m_Bytes.GetNum(); }
	// Write the whole buffer to another writer, returns false on a short write
	bool WriteTo(FWriter& rWriter) const { return rWriter.Write(GetPtr(), GetSize()) == GetSize(); }

	// Seek
	virtual void Seek(FSeekOrigin, fint Offset) override;
	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) override;
	// Flush data
	virtual void Flush() override { }

	// Ready to use
	virtual bool IsReady() const override { return true; }
	// Position in the stream
	virtual fint GetPosition() const override { return m_Position; }

private:
	FArray<uint8> m_Bytes;
	int m_Position = 0;
};

// ----------------------------------------------------------------
// Class:		FMemoryReader
// Description:	N/A
// ----------------------------------------------------------------
class FMemoryReader : public FReader
{
public:
	// Default constructor
	FMemoryReader() : m_pData(nullptr), m_Size(0), m_Position(0), m_FormatHash(0) {}
	// Construct from a memory writer
	FMemoryReader(const FMemoryWriter&, const char* pFilename = "");
	// Construct from a raw pointer
	FMemoryReader(const void* pData, fint Size, const char* pFilename = "");
	// Destruct
	~FMemoryReader();

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) override;
	// Seek
	virtual bool Seek(FSeekOrigin, fint Offset) override;

	// Ready to use
	virtual bool IsReady() const override { return m_pData != nullptr && m_Size > 0; }
	// Size left in stream
	virtual fint GetSize() const override { return m_Size; }
	// Position in the stream
	virtual fint GetPosition() const override { return m_Position; }
	// Hash of the extension of the source filename
	virtual uint32 GetFormatHash() const override { return m_FormatHash; }

private:
	const uint8* m_pData;
	fint m_Size;
	fint m_Position;
	uint32 m_FormatHash;
};
