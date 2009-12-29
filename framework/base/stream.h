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
		virtual void						Seek(ESeekOrigin, int Offset)	pure;

		virtual bool						IsEOF()					const;					// End of stream
		virtual bool						IsReady()				const	pure;			// Ready to use
		virtual int							GetSize()				const	pure;			// Size left in stream
		virtual int							GetPosition()			const	pure;			// Position in the stream
		virtual int32						GetSourceHash()			const	pure;			// Hash of the source filename or similar
		virtual int32						GetFormatHash()			const	pure;			// Hash of the extension of the source filename
		virtual CStaticString				GetDebugName()			const	{ return ""; }	// Source filename for debugging purposes

		void								Pipe(class COutputStream &);

		template <typename T> T 			Read()							{ T v; Read(v); return v; }
		template <typename T> T 			ReadLE() 						{ T v; ReadLE(v); return v; }
		template <typename T> T 			ReadBE() 						{ T v; ReadBE(v); return v; }

		template <typename T> void 			Read(T &v)						{ Read(&v, sizeof(T)); }
		template <typename T> void 			ReadLE(T &v) 					{ Read(v); Sys_ByteSwapLEtoCPU(v); }
		template <typename T> void 			ReadBE(T &v) 					{ Read(v); Sys_ByteSwapBEtoCPU(v); }

		template <typename T> CInputStream&	operator >> (T &v)				{ Read<T>(v); return *this; }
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

		template <typename T> COutputStream& operator << (T &v)						{ Write<T>(v); return *this; }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBlockReader
	// Description: Reads from source stream in blocks of kilobytes
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBlockReader : public CInputStream
	{
	public:
		explicit CBlockReader(CInputStream &rStream, int BufferSize = 4*1024);
		virtual ~CBlockReader();

		int									Read(void *pDest, int nBytes);
		void								Seek(ESeekOrigin, int Offset);

		bool								IsReady()				const;
		bool								IsEOF()					const;
		int									GetSize()				const;
		int									GetPosition()			const;
		int32								GetSourceHash()			const;
		int32								GetFormatHash()			const;
		CStaticString						GetDebugName()			const;

	private:
		CInputStream&						m_rStream;
		const int							m_BufferSize;
		int									m_BufferLeft;
		int8*								m_pBuffer;
		int8*								m_pBufferEnd;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBitReader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBitReader
	{
	public:
		explicit CBitReader(CInputStream &rStream) : m_rStream(rStream), m_Byte(0), m_iBit(255) { F_ASSERT(!rStream.IsReady()); }

		bool								ReadBit();
		bool								IsEOF() const { return m_rStream.IsEOF(); }

	private:
		CInputStream&						m_rStream;
		uint8								m_Byte;
		uint8								m_iBit;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMemoryReader 
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMemoryReader : public CInputStream
	{
	public:
		CMemoryReader(const void *pData, int Size, const char *pSource = "");
		~CMemoryReader();

		int									Read(void *pDest, int nBytes);
		void								Seek(ESeekOrigin, int Offset);

		bool								IsReady()		const	{ return m_pData != 0x0 && m_Size > 0; }
		int									GetSize()		const	{ return m_Size; }
		int									GetPosition()	const	{ return m_Position; }
		int32								GetSourceHash()	const	{ return m_SourceHash; }
		int32								GetFormatHash()	const	{ return m_FormatHash; }

	private:
		const int8*							m_pData;
		int32								m_Size;
		int32								m_Position;
		int32								m_SourceHash;
		int32								m_FormatHash;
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
}

#endif
