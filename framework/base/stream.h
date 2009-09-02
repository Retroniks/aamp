// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stream.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STREAM
#define FRAMEWORK_STREAM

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
			S_SET,
			S_CURRENT
		};

		CInputStream() { }
		virtual ~CInputStream() { }

		virtual int					Read(void *pDest, int nBytes)	pure;
		virtual void				Seek(ESeekOrigin, int Offset)	pure;

		virtual bool				IsEOF()					const;					// End of stream
		virtual bool				IsReady()				const	pure;			// Ready to use
		virtual int					GetHash()				const	pure;			// Hash of the source filename or similar
		virtual int					GetSize()				const	pure;			// Size left in stream
		virtual int					GetPosition()			const	pure;			// Position in the stream
		virtual CStaticString		GetFormat()				const	{ return ""; }	// Extension of the source filename
		virtual CStaticString		GetDebugName()			const	{ return ""; }	// Source filename for debugging purposes

		template <typename T> T 	Read()							{ T v; Read(v); return v; }
		template <typename T> T 	ReadLE() 						{ T v; ReadLE(v); return v; }
		template <typename T> T 	ReadBE() 						{ T v; ReadBE(v); return v; }

		template <typename T> void 	Read(T &v)						{ Read(&v, sizeof(T)); }
		template <typename T> void 	ReadLE(T &v) 					{ Read(v); CPU_ByteSwapLEtoCPU(v); }
		template <typename T> void 	ReadBE(T &v) 					{ Read(v); CPU_ByteSwapBEtoCPU(v); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBufferedInputStream
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBufferedInputStream : public CInputStream
	{
	public:
		explicit CBufferedInputStream(CInputStream &rStream, int BufferSize = 4*1024);
		virtual ~CBufferedInputStream();

		int				Read(void *pDest, int nBytes);
		void			Seek(ESeekOrigin, int Offset);

		bool			IsReady()		const;
		bool			IsEOF()			const;
		int				GetHash()		const;
		int				GetSize()		const;
		int				GetPosition()	const;
		CStaticString	GetFormat()		const;
		CStaticString	GetDebugName()	const;

	private:
		CInputStream&	m_rStream;
		const int		m_BufferSize;
		int				m_BufferLeft;
		int8*			m_pBuffer;
		int8*			m_pBufferEnd;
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

		virtual int					Write(const void *pSrc, int nBytes)		pure;
		virtual bool				IsReady()						const	pure;
		virtual int					GetPosition()					const	pure;
		virtual CStaticString		GetFormat()						const	{ return ""; }	// Extension of the source file or similar

		template <typename T> void	Write(const T &v)						{ Write(&v, sizeof(T)); }
		template <typename T> void	WriteLE(const T &v)						{ T c=v; CPU_ByteSwapCPUtoLE(c); Write(c); }
		template <typename T> void	WriteBE(const T &v)						{ T c=v; CPU_ByteSwapCPUtoBE(c); Write(c); }
	};
}

#endif
