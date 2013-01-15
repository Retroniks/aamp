// ----------------------------------------------------------------
// File: stream.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/array.h>
#include <framework/base/adt/string.h>

enum FSeekOrigin
{
	F_SEEK_SET,		// Set position where 0 is the begining
	F_SEEK_OFFSET	// Offset position
};

// ----------------------------------------------------------------
// Class:		FInputStream
// Description: N/A
// ----------------------------------------------------------------
class FStream
{
public:
	virtual ~FStream() { }

	// Returns true if ready, otherwise false
	virtual bool IsReady() const pure;
	// Returns the position within the stream where 0 is the beginning
	virtual fint GetPosition() const pure;
};

// ----------------------------------------------------------------
// Class:		FInputStream
// Description: N/A
// ----------------------------------------------------------------
class FInputStream : public FStream
{
	F_DISALLOW_COPY_AND_ASSIGN(FInputStream);

public:
	FInputStream() { }
	~FInputStream() { }

	// Read data
	virtual fint Read(void* pDest, fint nBytes) pure;
	// Seek
	virtual void Seek(FSeekOrigin, fint Offset) { F_BREAKPOINT; }

	// End of stream
	virtual bool IsEOF() const;
	// Ready to use
	virtual bool IsReady() const pure;
	// Size left in stream
	virtual fint GetSize() const pure;
	// Position in the stream
	virtual fint GetPosition() const pure;
	// Hash of the source filename or similar
	virtual uint32 GetSourceHash() const { return 0; }
	// Hash of the extension of the source filename
	virtual uint32 GetFormatHash() const { return 0; }
	// Source filename for debugging purposes
	virtual FStaticString GetDebugName() const { return ""; }

	// Templated read
	template <typename T> T Read() { T v; Read(v); return v; }
	// Templated read (little endian data)
	template <typename T> T ReadLE() { T v; ReadLE(v); return v; }
	// Templated read (big endian data)
	template <typename T> T ReadBE() { T v; ReadBE(v); return v; }
	// Templated read
	template <typename T> void Read(T& v) { Read(&v, sizeof(T)); }
	// Templated read (little endian data)
	template <typename T> void ReadLE(T& v) { Read(v); FByteSwapLEtoCPU(v); }
	// Templated read (big endian data)
	template <typename T> void ReadBE(T& v) { Read(v); FByteSwapBEtoCPU(v); }

	// Support for C++ serialize syntax
	friend FInputStream& operator >> (FInputStream& s, bool& v)			{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, char& v)			{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, fp32& v)			{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, fp64& v)			{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, int8& v)			{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, int16& v)		{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, int32& v)		{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, int64& v)		{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint8& v)		{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint16& v)		{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint32& v)		{ s.ReadLE(v); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint64& v)		{ s.ReadLE(v); return s; }
};

// ----------------------------------------------------------------
// Class:		FOutputStream
// Description: N/A
// ----------------------------------------------------------------
class FOutputStream : public FStream
{
	F_DISALLOW_COPY_AND_ASSIGN(FOutputStream);

public:
	FOutputStream() { }
	~FOutputStream() { }

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) pure;
	// Flush data
	virtual void Flush() pure;

	// Ready to use
	virtual bool IsReady() const pure;
	// Position in the stream
	virtual fint GetPosition() const pure;

	// Write function templates
	template <typename T> void Write(const T& v) { Write(&v, sizeof(T)); }
	template <typename T> void WriteLE(const T& v) { T c=v; FByteSwapCPUtoLE(c); Write(c); }
	template <typename T> void WriteBE(const T& v) { T c=v; FByteSwapCPUtoBE(c); Write(c); }

	// Support for C++ serialize syntax
	friend FOutputStream& operator << (FOutputStream& s, bool v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, char v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, fp32 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, fp64 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int8 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int16 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int32 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int64 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint8 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint16 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint32 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint64 v)		{ s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, const char* v);
	friend FOutputStream& operator << (FOutputStream& s, FInputStream& s2);
};

// ----------------------------------------------------------------
// Class:		FInputStreamChain
// Description: Stream that reads from another stream
// ----------------------------------------------------------------
class FInputStreamChain : public FInputStream
{
public:
	FInputStreamChain(FInputStream& rSource) : m_rSource(rSource) { }
	FInputStreamChain(FInputStream* pSource) : m_rSource(*pSource) { }

	fint Read(void* pDest, fint nBytes) { return m_rSource.Read(pDest, nBytes); }
	void Seek(FSeekOrigin Origin, fint Offset) { return m_rSource.Seek(Origin, Offset); }

	bool IsEOF() const { return m_rSource.IsEOF(); }
	bool IsReady() const { return m_rSource.IsReady(); }
	fint GetSize() const { return m_rSource.GetSize(); }
	fint GetPosition() const { return m_rSource.GetPosition(); }
	uint32 GetSourceHash() const { return m_rSource.GetSourceHash(); }
	uint32 GetFormatHash() const { return m_rSource.GetFormatHash(); }
	FStaticString GetDebugName() const { return m_rSource.GetDebugName(); }

private:
	FInputStream& m_rSource;
};

// ----------------------------------------------------------------
// Class:		FOutputStreamChain
// Description: Stream that writes to another stream
// ----------------------------------------------------------------
class FOutputStreamChain : public FOutputStream
{
public:
	FOutputStreamChain(FOutputStream& rDest) : m_rDest(rDest) { }
	FOutputStreamChain(FOutputStream* pDest) : m_rDest(*pDest) { }

	fint Write(const void* pSrc, fint nBytes) { return m_rDest.Write(pSrc, nBytes); }
	void Flush() { return m_rDest.Flush(); }

	bool IsReady() const { return m_rDest.IsReady(); }
	fint GetPosition() const { return m_rDest.GetPosition(); }

private:
	FOutputStream& m_rDest;
};

// ----------------------------------------------------------------
// Class:		FInputSubstream
// Description: N/A
// ----------------------------------------------------------------
class FInputSubstream : public FInputStreamChain
{
public:
	FInputSubstream(FInputStream& rSource, fint Offset, fint Length) : FInputStreamChain(rSource), m_Offset(Offset), m_Length(Length) { }

	void Seek(FSeekOrigin Origin, fint Offset)
	{
		if (Origin == F_SEEK_SET)
			return FInputStreamChain::Seek(Origin, m_Offset + Offset);
		else
			return FInputStreamChain::Seek(Origin, Offset);
	}

	fint GetSize() const { return m_Length; }
	fint GetPosition() const { return FInputStreamChain::GetPosition() - m_Offset; }

private:
	fint m_Offset;
	fint m_Length;
};

// ----------------------------------------------------------------
// Class:		FBlockReader
// Description: Reads from source stream in buffered blocks
// ----------------------------------------------------------------
class FBlockReader : public FInputStreamChain
{
public:
	FBlockReader(FInputStream& rStream, int BufferSize = F_KILOBYTES(4));
	~FBlockReader();

	fint Read(void* pDest, fint nBytes);
	void Seek(FSeekOrigin, fint Offset);

	bool IsEOF() const;
	fint GetPosition() const;

private:
	int32 m_BufferSize;
	int32 m_BufferLeft;
	int8* m_pBuffer;
	int8* m_pBufferEnd;
};

// ----------------------------------------------------------------
// Class:		FBlockWriter
// Description: Writes in buffered blocks
// ----------------------------------------------------------------
class FBlockWriter : public FOutputStreamChain
{
public:
	FBlockWriter(FOutputStream& rStream, int BufferSize = F_KILOBYTES(4));
	~FBlockWriter();

	fint Write(const void* pSrc, fint nBytes);
	void Flush();

	fint GetPosition() const;

private:
	void InternalFlush();

	int32 m_BufferSize;
	int32 m_BufferPos;
	int8* m_pBuffer;
};
	
// ----------------------------------------------------------------
// Class:		FBitReader
// Description: N/A
// ----------------------------------------------------------------
class FBitReader : public FInputStreamChain
{
public:
	// nTrailBits is the number of unused bits at end of the last byte
	FBitReader(FInputStream& rStream, uint8 nTrailBits);

	fint Read(void* pDest, fint nBytes);
	int ReadBit();
	uint8 ReadByte();

	bool IsEOF() const;

private:
	uint8 m_Byte;
	uint8 m_iBit;
	uint8 m_nTrailBits;
};

// ----------------------------------------------------------------
// Class:		FBitWriter
// Description: N/A
// ----------------------------------------------------------------
class FBitWriter : public FOutputStream
{
public:
	FBitWriter();

	fint Write(const void* pSrc, fint nBytes);
	void WriteBit(int Bit);
	void WriteByte(uint8 Byte);
	void Flush() { }
	void Flush(FOutputStream&, bool bWriteTrailBits);

	bool IsReady() const { return true; }
	fint GetPosition() const { return m_Bytes.GetLength(); }

private:
	FArrayPOD<uint8> m_Bytes;
	uint32 m_iBit;
};

// ----------------------------------------------------------------
// Class:		FMemoryWriter
// Description: N/A
// ----------------------------------------------------------------
class FMemoryWriter : public FOutputStream
{
public:
	fint Write(const void* pSrc, fint nBytes);
	void Flush() { }

	bool IsReady() const { return true; }
	fint GetSize() const { return m_Bytes.GetLength(); }
	fint GetPosition() const { return m_Bytes.GetLength(); }
	const uint8* GetPtr() const { return m_Bytes.GetPtr(); }

private:
	FArrayPOD<uint8> m_Bytes;
};

// ----------------------------------------------------------------
// Class:		FMemoryReader
// Description: N/A
// ----------------------------------------------------------------
class FMemoryReader : public FInputStream
{
public:
	FMemoryReader(const FMemoryWriter&, const char* pFilename = "");
	FMemoryReader(const void* pData, int Size, const char* pFilename = "");
	~FMemoryReader();

	fint Read(void* pDest, fint nBytes);
	void Seek(FSeekOrigin, fint Offset);

	bool IsReady() const { return m_pData != nullptr && m_Size > 0; }
	fint GetSize() const { return m_Size; }
	fint GetPosition() const { return m_Position; }
	uint32 GetSourceHash() const { return m_SourceHash; }
	uint32 GetFormatHash() const { return m_FormatHash; }

private:
	const uint8* m_pData;
	fint m_Size;
	fint m_Position;
	uint32 m_SourceHash;
	uint32 m_FormatHash;
};
