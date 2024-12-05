// ----------------------------------------------------------------
// File: stream.h
//
// Copyright (C) Marcus Buretorp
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
// Class:		FReader
// Description: N/A
// ----------------------------------------------------------------
class FReader
{
public:
	FReader() { }
	virtual ~FReader() { }

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) pure;
	// Seek
	virtual bool Seek(FSeekOrigin, fint /*Offset*/) { F_BREAKPOINT; return false; /* Not implemented */ }

	// End of stream
	virtual bool IsEOF() const;
	// Ready to use
	virtual bool IsReady() const pure;
	// Size left in stream
	virtual fint GetSize() const pure;
	// Position in the stream
	virtual fint GetPosition() const pure;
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
	// Templated seek
	template <typename T> bool Skip() { return Seek(FSeekOrigin::F_SEEK_CURRENT, sizeof(T)); }

	// Support for C++ serialize syntax
	friend FReader& operator >> (FReader& s, bool& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, char& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, fp32& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, fp64& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, int8& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, int16& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, int32& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, int64& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, uint8& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, uint16& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, uint32& v) { F_VERIFY(s.ReadLE(v)); return s; }
	friend FReader& operator >> (FReader& s, uint64& v) { F_VERIFY(s.ReadLE(v)); return s; }

protected:
	static uint32 GetFormatFromFilename(const char* pFilename);
};

// ----------------------------------------------------------------
// Function:	ReadArray
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FReader::ReadArray(T* p, int n)
{
	const fint Size = n * sizeof(T);
	return Read(p, Size) == Size;
}

// ----------------------------------------------------------------
// Function:	ReadArrayLE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
bool FReader::ReadArrayLE(T* p, int n)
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
bool FReader::ReadArrayBE(T* p, int n)
{
	if (!ReadArray(p, n))
		return false;

	while (n--)
		FByteSwapBEtoCPU(*p++);

	return true;
}

// ----------------------------------------------------------------
// Class:		FWriter
// Description: N/A
// ----------------------------------------------------------------
class FWriter
{
public:
	FWriter() { }
	virtual ~FWriter() { }

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) pure;
	// Seek
	virtual void Seek(FSeekOrigin, fint /*Offset*/) { F_BREAKPOINT; /* Not implemented */ }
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
	fint Write(FReader& rInputStream, fint nBytes);

	// Support for C++ serialize syntax
	friend FWriter& operator << (FWriter& s, bool v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, char v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, fp32 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, fp64 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, int8 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, int16 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, int32 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, int64 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, uint8 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, uint16 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, uint32 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, uint64 v) { s.WriteLE(v); return s; }
	friend FWriter& operator << (FWriter& s, const char* v);
	friend FWriter& operator << (FWriter& s, FReader& s2);
	friend FWriter& operator << (FWriter& s, FReader* s2) { return s << *s2; }
};

// ----------------------------------------------------------------
// Function:	WriteArrayLE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FWriter::WriteArrayLE(const T* p, int n)
{
	while (n--)
		WriteLE(*p++);
}

// ----------------------------------------------------------------
// Function:	WriteArrayBE
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FWriter::WriteArrayBE(const T* p, int n)
{
	while (n--)
		WriteBE(*p++);
}

// ----------------------------------------------------------------
// Class:		FChainReader
// Description: Reader that reads from another reader
// ----------------------------------------------------------------
class FChainReader : public FReader
{
public:
	FChainReader() : m_pSource(nullptr) { }
	FChainReader(FReader& rSource) : m_pSource(&rSource) { }
	FChainReader(FReader* pSource) : m_pSource(pSource) { }

	virtual fint Read(void* pDest, fint nBytes) override { return m_pSource->Read(pDest, nBytes); }
	virtual bool Seek(FSeekOrigin Origin, fint Offset) override { return m_pSource->Seek(Origin, Offset); }

	virtual bool IsEOF() const override { return m_pSource->IsEOF(); }
	virtual bool IsReady() const override { return m_pSource->IsReady(); }
	virtual fint GetSize() const override { return m_pSource->GetSize(); }
	virtual fint GetPosition() const override { return m_pSource->GetPosition(); }
	virtual uint32 GetFormatHash() const override { return m_pSource->GetFormatHash(); }
	virtual FStaticString GetDebugName() const override { return m_pSource->GetDebugName(); }

private:
	FReader* m_pSource;
};

// ----------------------------------------------------------------
// Class:		FChainWriter
// Description: Writer that writes to another writer
// ----------------------------------------------------------------
class FChainWriter : public FWriter
{
public:
	FChainWriter(FWriter& rDest) : m_pDest(&rDest) { }
	FChainWriter(FWriter* pDest) : m_pDest(pDest) { }

	virtual fint Write(const void* pSrc, fint nBytes) override { return m_pDest->Write(pSrc, nBytes); }
	virtual void Seek(FSeekOrigin Origin, fint Offset) override { return m_pDest->Seek(Origin, Offset); }
	virtual void Flush() override { return m_pDest->Flush(); }

	virtual bool IsReady() const override { return m_pDest->IsReady(); }
	virtual fint GetPosition() const override { return m_pDest->GetPosition(); }

private:
	FWriter* m_pDest;
};

// ----------------------------------------------------------------
// Class:		FBlockReader
// Description: Reads from source stream in buffered blocks
// ----------------------------------------------------------------
class FBlockReader : public FChainReader
{
public:
	FBlockReader(FReader&);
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
class FBlockWriter : public FChainWriter
{
public:
	FBlockWriter(FWriter&);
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
class FBitReader : public FChainReader
{
public:
	// nTrailBits is the number of unused bits at end of the last byte
	FBitReader(FReader& rStream, uint8 nTrailBits);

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
class FBitWriter : public FWriter
{
public:
	FBitWriter();

	virtual fint Write(const void* pSrc, fint nBytes) override;
	void WriteBit(int Bit);
	void WriteByte(uint8 Byte);
	virtual void Flush() override { }
	void Flush(FWriter&, bool bWriteTrailBits);

	virtual bool IsReady() const override { return true; }
	virtual fint GetPosition() const override { return m_Bytes.GetNum(); }

private:
	FArray<uint8> m_Bytes;
	uint32 m_iBit;
};

// ----------------------------------------------------------------
// Class:		FMemoryWriter
// Description: N/A
// ----------------------------------------------------------------
class FMemoryWriter : public FWriter
{
public:
	FMemoryWriter() : m_Position(0) { }
	~FMemoryWriter() { }

	void Clear();
	void Reserve(int Size);

	virtual void Seek(FSeekOrigin, fint Offset) override;
	virtual fint Write(const void* pSrc, fint nBytes) override;
	virtual void Flush() override { }

	virtual bool IsReady() const override { return true; }
	virtual fint GetPosition() const override { return m_Position; }
	const uint8* GetPtr() const { return m_Bytes.GetPtr(); }
	fint GetSize() const { return m_Bytes.GetNum(); }

private:
	FArray<uint8> m_Bytes;
	int m_Position;
};

// ----------------------------------------------------------------
// Class:		FMemoryReader
// Description: N/A
// ----------------------------------------------------------------
class FMemoryReader : public FReader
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
	virtual uint32 GetFormatHash() const override { return m_FormatHash; }

private:
	const uint8* m_pData;
	fint m_Size;
	fint m_Position;
	uint32 m_FormatHash;
};
