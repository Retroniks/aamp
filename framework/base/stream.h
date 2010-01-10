// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stream.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STREAM
#define FRAMEWORK_STREAM

#include <framework/base/array.h>
#include <framework/base/system.h>
#include <framework/base/staticstring.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CInputStream
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CInputStream
	{
		F_CLASS_COPYPROTECT(CInputStream);

	public:
		enum ESeekOrigin
		{
			S_SET,		// Set position where 0 is the begining
			S_OFFSET	// Offset position
		};

		CInputStream() { }
		virtual ~CInputStream() { }

		virtual int							Read(void *pDest, int nBytes)	pure;
		virtual void						Seek(ESeekOrigin, int Offset)	{ F_BREAKPOINT; }

		virtual bool						IsEOF()					const;					// End of stream
		virtual bool						IsReady()				const	pure;			// Ready to use
		virtual int							GetSize()				const	pure;			// Size left in stream
		virtual int							GetPosition()			const	pure;			// Position in the stream
		virtual int32						GetSourceHash()			const	{ return 0; }	// Hash of the source filename or similar
		virtual int32						GetFormatHash()			const	{ return 0; }	// Hash of the extension of the source filename
		virtual CStaticString				GetDebugName()			const	{ return ""; }	// Source filename for debugging purposes

		void								Pipe(class COutputStream &);

		template <typename T> T 			Read()							{ T v; Read(v); return v; }
		template <typename T> T 			ReadLE() 						{ T v; ReadLE(v); return v; }
		template <typename T> T 			ReadBE() 						{ T v; ReadBE(v); return v; }

		template <typename T> void 			Read(T &v)						{ Read(&v, sizeof(T)); }
		template <typename T> void 			ReadLE(T &v) 					{ Read(v); Sys_ByteSwapLEtoCPU(v); }
		template <typename T> void 			ReadBE(T &v) 					{ Read(v); Sys_ByteSwapBEtoCPU(v); }

		// Support for C++ serialize syntax
		friend CInputStream& operator >> (CInputStream &s, bool &v)			{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, char &v)			{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, fp32 &v)			{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, fp64 &v)			{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, int8 &v)			{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, int16 &v)		{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, int32 &v)		{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, uint8 &v)		{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, uint16 &v)		{ s.Read(v); return s; }
		friend CInputStream& operator >> (CInputStream &s, uint32 &v)		{ s.Read(v); return s; }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		COutputStream
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class COutputStream
	{
		F_CLASS_COPYPROTECT(COutputStream);

	public:
		COutputStream() { }
		virtual ~COutputStream() { }

		virtual int							Write(const void *pSrc, int nBytes)		pure;
		virtual bool						IsReady()						const	pure;
		virtual int							GetPosition()					const	pure;

		template <typename T> void			Write(const T &v)						{ Write(&v, sizeof(T)); }
		template <typename T> void			WriteLE(const T &v)						{ T c=v; Sys_ByteSwapCPUtoLE(c); Write(c); }
		template <typename T> void			WriteBE(const T &v)						{ T c=v; Sys_ByteSwapCPUtoBE(c); Write(c); }

		// Support for C++ serialize syntax
		friend COutputStream& operator << (COutputStream &s, const bool &v)			{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const char &v)			{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const fp32 &v)			{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const fp64 &v)			{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const int8 &v)			{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const int16 &v)		{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const int32 &v)		{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const uint8 &v)		{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const uint16 &v)		{ s.Write(v); return s; }
		friend COutputStream& operator << (COutputStream &s, const uint32 &v)		{ s.Write(v); return s; }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CInputStreamChain
	// Description: Stream that reads from another stream
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CInputStreamChain : public CInputStream
	{
	public:
		explicit CInputStreamChain(CInputStream &rStream) : m_rStream(rStream) { }
		explicit CInputStreamChain(CInputStream *pStream) : m_rStream(*pStream) { }

		int									Read(void *pDest, int nBytes)	{ return m_rStream.Read(pDest, nBytes); }
		void								Seek(ESeekOrigin S, int Offset)	{ return m_rStream.Seek(S, Offset); }

		bool								IsReady()				const	{ return m_rStream.IsReady(); }
		bool								IsEOF()					const	{ return m_rStream.IsEOF(); }
		int									GetSize()				const	{ return m_rStream.GetSize(); }
		int									GetPosition()			const	{ return m_rStream.GetPosition(); }
		int32								GetSourceHash()			const	{ return m_rStream.GetSourceHash(); }
		int32								GetFormatHash()			const	{ return m_rStream.GetFormatHash(); }
		CStaticString						GetDebugName()			const	{ return m_rStream.GetDebugName(); }

	private:
		CInputStream&						m_rStream;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBlockReader
	// Description: Reads from source stream in blocks of kilobytes
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBlockReader : public CInputStreamChain
	{
	public:
		explicit CBlockReader(CInputStream &rStream, int BufferSize = 4*1024);
		virtual ~CBlockReader();

		int									Read(void *pDest, int nBytes);
		void								Seek(ESeekOrigin, int Offset);

		bool								IsEOF()					const;
		int									GetPosition()			const;

	private:
		const int							m_BufferSize;
		int									m_BufferLeft;
		int8*								m_pBuffer;
		int8*								m_pBufferEnd;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBitReader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBitReader : public CInputStreamChain
	{
	public:
		// nTrailBits is the number of unused bits at end of the last byte
		explicit CBitReader(CInputStream &rStream, uint8 nTrailBits);

		int									Read(void *pDest, int nBytes);
		int									ReadBit();
		uint8								ReadByte();

		bool								IsEOF() const;

	private:
		uint8								m_Byte;
		uint8								m_iBit;
		uint8								m_nTrailBits;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBitWriter
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBitWriter : public COutputStream
	{
	public:
		CBitWriter();

		int									Write(const void *pSrc, int nBytes);
		void								WriteBit(int Bit);
		void								WriteByte(uint8 Byte);
		void								Flush(COutputStream &, bool bWriteTrailBits);

		bool								IsReady() const { return true; }
		int									GetPosition() const { return m_Bytes.GetSize(); }

	private:
		TArray<uint8>						m_Bytes;
		uint32								m_iBit;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMemoryWriter
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMemoryWriter : public COutputStream
	{
	public:
		int									Write(const void *pSrc, int nBytes);
		bool								IsReady()		const	{ return true; }
		int									GetSize()		const	{ return m_Mem.GetSize(); }
		int									GetPosition()	const	{ return m_Mem.GetSize(); }
		const uint8*						GetPtr()		const	{ return m_Mem.GetPtr(); }

	private:
		TArrayPOD<uint8> m_Mem;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMemoryReader 
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMemoryReader : public CInputStream
	{
	public:
		CMemoryReader(const CMemoryWriter &, const char *pFilename = "");
		CMemoryReader(const void *pData, int Size, const char *pFilename = "");
		~CMemoryReader();

		int									Read(void *pDest, int nBytes);
		void								Seek(ESeekOrigin, int Offset);

		bool								IsReady()		const	{ return m_pData != 0x0 && m_Size > 0; }
		int									GetSize()		const	{ return m_Size; }
		int									GetPosition()	const	{ return m_Position; }
		int32								GetSourceHash()	const	{ return m_SourceHash; }
		int32								GetFormatHash()	const	{ return m_FormatHash; }

	private:
		const uint8*						m_pData;
		int32								m_Size;
		int32								m_Position;
		int32								m_SourceHash;
		int32								m_FormatHash;
	};
}

#endif
