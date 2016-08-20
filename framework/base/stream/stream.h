// ----------------------------------------------------------------
// File: stream.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/staticstring.h>

enum FSeekOrigin
{
	F_SEEK_BEGIN,	// Seek relative to beginning of stream
	F_SEEK_END,		// Seek relative to end of stream
	F_SEEK_CURRENT	// Seek relative to current position
};

// ----------------------------------------------------------------
// Class:		FInputStream
// Description: N/A
// ----------------------------------------------------------------
class FInputStream
{
public:
	FInputStream() { }
	virtual ~FInputStream() { }

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) pure;
	// Seek
	virtual bool Seek(FSeekOrigin, fint Offset) { F_BREAKPOINT; return false; /* Not implemented */ }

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
	template <typename T> bool Read(T& v) { return Read(&v, sizeof(T)) == sizeof(T); }
	// Templated read with LE byte-swap
	template <typename T> bool ReadLE(T& v) { if (!Read(v)) return false; FByteSwapLEtoCPU(v); return true; }
	// Templated read with BE byte-swap
	template <typename T> bool ReadBE(T& v) { if (!Read(v)) return false; FByteSwapBEtoCPU(v); return true; }
	// Templated array read
	template <typename T> bool ReadArray(T* p, int n);
	// Templated array read with LE byte-swap
	template <typename T> bool ReadArrayLE(T* p, int n);
	// Templated array read with BE byte-swap
	template <typename T> bool ReadArrayBE(T* p, int n);

	// Support for C++ serialize syntax
	friend FInputStream& operator >> (FInputStream& s, bool& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, char& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, fp32& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, fp64& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, int8& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, int16& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, int32& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, int64& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint8& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint16& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint32& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FInputStream& operator >> (FInputStream& s, uint64& v) { F_VERIFY(s.ReadLE(v)); return s; }
};

// ----------------------------------------------------------------
// Function:	ReadArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FInputStream::ReadArray(T* p, int n)
{
	const fint Size = n * sizeof(T);
	return Read(p, Size) == Size;
}

// ----------------------------------------------------------------
// Function:	ReadArrayLE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FInputStream::ReadArrayLE(T* p, int n)
{
	if (!ReadArray(p, n))
		return false;

	while (n--)
		FByteSwapLEtoCPU(*p++);

	return true;
}

// ----------------------------------------------------------------
// Function:	ReadArrayBE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FInputStream::ReadArrayBE(T* p, int n)
{
	if (!ReadArray(p, n))
		return false;

	while (n--)
		FByteSwapBEtoCPU(*p++);

	return true;
}

// ----------------------------------------------------------------
// Class:		FOutputStream
// Description: N/A
// ----------------------------------------------------------------
class FOutputStream
{
public:
	FOutputStream() { }
	virtual ~FOutputStream() { }

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) pure;
	// Seek
	virtual void Seek(FSeekOrigin, fint Offset) { F_BREAKPOINT; /* Not implemented */ }
	// Flush data
	virtual void Flush() pure;

	// Ready to use
	virtual bool IsReady() const pure;
	// Position in the stream
	virtual fint GetPosition() const pure;

	// Templated write
	template <typename T> void Write(const T& v) { F_VERIFY(Write(&v, sizeof(T)) == sizeof(T)); }
	// Templated write (little endian data)
	template <typename T> void WriteLE(const T& v) { T c=v; FByteSwapCPUtoLE(c); Write(c); }
	// Templated write (big endian data)
	template <typename T> void WriteBE(const T& v) { T c=v; FByteSwapCPUtoBE(c); Write(c); }
	// Templated array write with LE byte-swap
	template <typename T> void WriteArrayLE(const T* p, int n);
	// Templated array write with BE byte-swap
	template <typename T> void WriteArrayBE(const T* p, int n);

	// Write from input stream
	fint Write(FInputStream& rInputStream, fint nBytes);

	// Support for C++ serialize syntax
	friend FOutputStream& operator << (FOutputStream& s, bool v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, char v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, fp32 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, fp64 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int8 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int16 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int32 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, int64 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint8 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint16 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint32 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, uint64 v) { s.WriteLE(v); return s; }
	friend FOutputStream& operator << (FOutputStream& s, const char* v);
	friend FOutputStream& operator << (FOutputStream& s, FInputStream& s2);
};

// ----------------------------------------------------------------
// Function:	WriteArrayLE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FOutputStream::WriteArrayLE(const T* p, int n)
{
	while (n--)
		WriteLE(*p++);
}

// ----------------------------------------------------------------
// Function:	WriteArrayBE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FOutputStream::WriteArrayBE(const T* p, int n)
{
	while (n--)
		WriteBE(*p++);
}

// ----------------------------------------------------------------
// Class:		FInputStreamChain
// Description: Stream that reads from another stream
// ----------------------------------------------------------------
class FInputStreamChain : public FInputStream
{
public:
	FInputStreamChain() : m_pSource(nullptr) { }
	FInputStreamChain(FInputStream& rSource) : m_pSource(&rSource) { }
	FInputStreamChain(FInputStream* pSource) : m_pSource(pSource) { }

	virtual fint Read(void* pDest, fint nBytes) override { return m_pSource->Read(pDest, nBytes); }
	virtual bool Seek(FSeekOrigin Origin, fint Offset) override { return m_pSource->Seek(Origin, Offset); }

	virtual bool IsEOF() const override { return m_pSource->IsEOF(); }
	virtual bool IsReady() const override { return m_pSource->IsReady(); }
	virtual fint GetSize() const override { return m_pSource->GetSize(); }
	virtual fint GetPosition() const override { return m_pSource->GetPosition(); }
	virtual uint32 GetSourceHash() const override { return m_pSource->GetSourceHash(); }
	virtual uint32 GetFormatHash() const override { return m_pSource->GetFormatHash(); }
	virtual FStaticString GetDebugName() const override { return m_pSource->GetDebugName(); }

private:
	FInputStream* m_pSource;
};

// ----------------------------------------------------------------
// Class:		FOutputStreamChain
// Description: Stream that writes to another stream
// ----------------------------------------------------------------
class FOutputStreamChain : public FOutputStream
{
public:
	FOutputStreamChain(FOutputStream& rDest) : m_pDest(&rDest) { }
	FOutputStreamChain(FOutputStream* pDest) : m_pDest(pDest) { }

	virtual fint Write(const void* pSrc, fint nBytes) override { return m_pDest->Write(pSrc, nBytes); }
	virtual void Seek(FSeekOrigin Origin, fint Offset) override { return m_pDest->Seek(Origin, Offset); }
	virtual void Flush() override { return m_pDest->Flush(); }

	virtual bool IsReady() const override { return m_pDest->IsReady(); }
	virtual fint GetPosition() const override { return m_pDest->GetPosition(); }

private:
	FOutputStream* m_pDest;
};

// ----------------------------------------------------------------
// Class:		FInputSubstream
// Description: N/A
// ----------------------------------------------------------------
class FInputSubstream : public FInputStreamChain
{
public:
	FInputSubstream() : m_Offset(0), m_Size(0) { }
	FInputSubstream(FInputStream& rSource, fint Offset, fint Size) : FInputStreamChain(rSource), m_Offset(Offset), m_Size(Size) { }

	virtual fint Read(void* pDest, fint nBytes) override;
	virtual bool Seek(FSeekOrigin Origin, fint Offset) override;

	virtual fint GetSize() const override { return m_Size; }
	virtual fint GetPosition() const override { return FInputStreamChain::GetPosition() - m_Offset; }

private:
	fint m_Offset;
	fint m_Size;
};

// ----------------------------------------------------------------
// Class:		FBlockReader
// Description: Reads from source stream in buffered blocks
// ----------------------------------------------------------------
class FBlockReader : public FInputStreamChain
{
public:
	FBlockReader(FInputStream& rStream);
	~FBlockReader();

	virtual fint Read(void* pDest, fint nBytes) override;
	virtual bool Seek(FSeekOrigin, fint Offset) override;

	virtual bool IsEOF() const override;
	virtual fint GetPosition() const override;

private:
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
	FBlockWriter(FOutputStream& rStream);
	~FBlockWriter();

	virtual fint Write(const void* pSrc, fint nBytes) override;
	virtual void Seek(FSeekOrigin, fint Offset) override;
	virtual void Flush() override;

	virtual fint GetPosition() const override;

private:
	void InternalFlush();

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

	virtual fint Read(void* pDest, fint nBytes) override;

	int ReadBit();
	uint8 ReadByte();

	virtual bool IsEOF() const override;
	virtual fint GetPosition() const override;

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

	virtual fint Write(const void* pSrc, fint nBytes) override;
	void WriteBit(int Bit);
	void WriteByte(uint8 Byte);
	virtual void Flush() override { }
	void Flush(FOutputStream&, bool bWriteTrailBits);

	virtual bool IsReady() const override { return true; }
	virtual fint GetPosition() const override { return m_Bytes.GetNum(); }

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
	FMemoryWriter() : m_Position(0) { }
	~FMemoryWriter() { }

	void Clear();
	void Reserve(int Size);

	virtual void Seek(FSeekOrigin, fint Offset);
	virtual fint Write(const void* pSrc, fint nBytes);
	virtual void Flush() { }

	virtual bool IsReady() const override { return true; }
	virtual fint GetPosition() const override { return m_Position; }
	const uint8* GetPtr() const { return m_Bytes.GetPtr(); }
	fint GetSize() const { return m_Bytes.GetNum(); }

private:
	FArrayPOD<uint8> m_Bytes;
	int m_Position;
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

	virtual fint Read(void* pDest, fint nBytes) override;
	virtual bool Seek(FSeekOrigin, fint Offset) override;

	virtual bool IsReady() const override { return m_pData != nullptr && m_Size > 0; }
	virtual fint GetSize() const override { return m_Size; }
	virtual fint GetPosition() const override { return m_Position; }
	virtual uint32 GetSourceHash() const override { return m_SourceHash; }
	virtual uint32 GetFormatHash() const override { return m_FormatHash; }

private:
	const uint8* m_pData;
	fint m_Size;
	fint m_Position;
	uint32 m_SourceHash;
	uint32 m_FormatHash;
};
