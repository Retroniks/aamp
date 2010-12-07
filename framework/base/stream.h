// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stream.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STREAM_H
#define FRAMEWORK_STREAM_H

#include <framework/base/array.h>
#include <framework/base/string.h>
#include <framework/system/system.h>

enum FSeekOrigin
{
	F_SEEK_SET,		// Set position where 0 is the begining
	F_SEEK_OFFSET	// Offset position
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStream
{
public:
	virtual ~FStream() { }

	virtual bool				IsReady()						const	pure;
	virtual int					GetPosition()					const	pure;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputStream : public FStream
{
	F_CLASS_COPYPROTECT(FInputStream);

public:
	FInputStream() { }
	~FInputStream() { }

	virtual int					Read(void* pDest, int nBytes)			pure;
	virtual void				Seek(FSeekOrigin, int Offset)			{ F_BREAKPOINT; }

	virtual bool				IsEOF()							const;					// End of stream
	virtual bool				IsReady()						const	pure;			// Ready to use
	virtual int					GetSize()						const	pure;			// Size left in stream
	virtual int					GetPosition()					const	pure;			// Position in the stream
	virtual uint32				GetSourceHash()					const	{ return 0; }	// Hash of the source filename or similar
	virtual uint32				GetFormatHash()					const	{ return 0; }	// Hash of the extension of the source filename
	virtual FStaticString		GetDebugName()					const	{ return ""; }	// Source filename for debugging purposes

	// Read function templates
	template <typename T> T 	Read()									{ T v; Read(v); return v; }
	template <typename T> T 	ReadLE() 								{ T v; ReadLE(v); return v; }
	template <typename T> T 	ReadBE() 								{ T v; ReadBE(v); return v; }

	template <typename T> void 	Read(T& v)								{ Read(&v, sizeof(T)); }
	template <typename T> void 	ReadLE(T& v) 							{ Read(v); FByteSwapLEtoCPU(v); }
	template <typename T> void 	ReadBE(T& v) 							{ Read(v); FByteSwapBEtoCPU(v); }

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FOutputStream
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FOutputStream : public FStream
{
	F_CLASS_COPYPROTECT(FOutputStream);

public:
	FOutputStream() { }
	~FOutputStream() { }

	virtual int					Write(const void* pSrc, int nBytes)		pure;
	virtual void				Flush()									pure;

	virtual bool				IsReady()						const	pure;
	virtual int					GetPosition()					const	pure;

	// Write function templates
	template <typename T> void	Write(const T& v)						{ Write(&v, sizeof(T)); }
	template <typename T> void	WriteLE(const T& v)						{ T c=v; FByteSwapCPUtoLE(c); Write(c); }
	template <typename T> void	WriteBE(const T& v)						{ T c=v; FByteSwapCPUtoBE(c); Write(c); }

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputStreamChain
// Description: Stream that reads from another stream
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputStreamChain : public FInputStream
{
public:
	FInputStreamChain(FInputStream& rStream) : m_rStream(rStream) { }
	FInputStreamChain(FInputStream* pStream) : m_rStream(*pStream) { }

	int				Read(void* pDest, int nBytes)						{ return m_rStream.Read(pDest, nBytes); }
	void			Seek(FSeekOrigin S, int Offset)						{ return m_rStream.Seek(S, Offset); }

	bool			IsReady()									const	{ return m_rStream.IsReady(); }
	bool			IsEOF()										const	{ return m_rStream.IsEOF(); }
	int				GetSize()									const	{ return m_rStream.GetSize(); }
	int				GetPosition()								const	{ return m_rStream.GetPosition(); }
	uint32			GetSourceHash()								const	{ return m_rStream.GetSourceHash(); }
	uint32			GetFormatHash()								const	{ return m_rStream.GetFormatHash(); }
	FStaticString	GetDebugName()								const	{ return m_rStream.GetDebugName(); }

private:
	FInputStream&	m_rStream;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FOutputStreamChain
// Description: Stream that writes to another stream
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FOutputStreamChain : public FOutputStream
{
public:
	FOutputStreamChain(FOutputStream& rStream) : m_rStream(rStream) { }
	FOutputStreamChain(FOutputStream* pStream) : m_rStream(*pStream) { }

	int				Write(const void* pSrc, int nBytes)					{ return m_rStream.Write(pSrc, nBytes); }
	void			Flush()												{ return m_rStream.Flush(); }

	bool			IsReady()									const	{ return m_rStream.IsReady(); }
	int				GetPosition()								const	{ return m_rStream.GetPosition(); }

private:
	FOutputStream&	m_rStream;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBlockReader
// Description: Reads from source stream in buffered blocks
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBlockReader : public FInputStreamChain
{
public:
	FBlockReader(FInputStream& rStream, int BufferSize = F_KILOBYTES(4));
	~FBlockReader();

	int		Read(void* pDest, int nBytes);
	void	Seek(FSeekOrigin, int Offset);

	bool	IsEOF() const;
	int		GetPosition() const;

private:
	int32	m_BufferSize;
	int32	m_BufferLeft;
	int8*	m_pBuffer;
	int8*	m_pBufferEnd;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBlockWriter
// Description: Writes in buffered blocks
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBlockWriter : public FOutputStreamChain
{
public:
	FBlockWriter(FOutputStream& rStream, int BufferSize = F_KILOBYTES(4));
	~FBlockWriter();

	int		Write(const void* pSrc, int nBytes);
	void	Flush();

	int		GetPosition() const;

private:
	void	InternalFlush();

	int32	m_BufferSize;
	int32	m_BufferPos;
	int8*	m_pBuffer;
};
	
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBitReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBitReader : public FInputStreamChain
{
public:
	// nTrailBits is the number of unused bits at end of the last byte
	FBitReader(FInputStream& rStream, uint8 nTrailBits);

	int		Read(void* pDest, int nBytes);
	int		ReadBit();
	uint8	ReadByte();

	bool	IsEOF() const;

private:
	uint8	m_Byte;
	uint8	m_iBit;
	uint8	m_nTrailBits;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBitWriter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBitWriter : public FOutputStream
{
public:
	FBitWriter();

	int		Write(const void* pSrc, int nBytes);
	void	WriteBit(int Bit);
	void	WriteByte(uint8 Byte);
	void	Flush() { }
	void	Flush(FOutputStream&, bool bWriteTrailBits);

	bool	IsReady() const	{ return true; }
	int		GetPosition() const { return m_Bytes.GetSize(); }

private:
	FArrayPOD<uint8> m_Bytes;
	uint32 m_iBit;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemoryWriter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMemoryWriter : public FOutputStream
{
public:
	int				Write(const void* pSrc, int nBytes);
	void			Flush() { }

	bool			IsReady() const		{ return true; }
	int				GetSize() const		{ return m_Bytes.GetSize(); }
	int				GetPosition() const	{ return m_Bytes.GetSize(); }
	const uint8*	GetPtr() const		{ return m_Bytes.GetPtr(); }

private:
	FArrayPOD<uint8> m_Bytes;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMemoryReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMemoryReader : public FInputStream
{
public:
	FMemoryReader(const FMemoryWriter&, const char* pFilename = "");
	FMemoryReader(const void* pData, int Size, const char* pFilename = "");
	~FMemoryReader();

	int				Read(void* pDest, int nBytes);
	void			Seek(FSeekOrigin, int Offset);

	bool			IsReady()		const	{ return m_pData != 0x0 && m_Size > 0; }
	int				GetSize()		const	{ return m_Size; }
	int				GetPosition()	const	{ return m_Position; }
	uint32			GetSourceHash()	const	{ return m_SourceHash; }
	uint32			GetFormatHash()	const	{ return m_FormatHash; }

private:
	const uint8*	m_pData;
	int32			m_Size;
	int32			m_Position;
	uint32			m_SourceHash;
	uint32			m_FormatHash;
};

#endif
