// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stream.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STREAM
#define FRAMEWORK_STREAM

#include <framework/base/endian.h>
#include <framework/base/nocopy.h>
#include <framework/base/staticstring.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CInputStream
	// Description: None
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CInputStream : CNoCopy
	{
	public:
		enum ESeekOrigin
		{
			S_SET,
			S_CURRENT
		};

		virtual ~CInputStream() { }

		virtual int					Read(void *pDest, int NumBytes)	pure;
		virtual void				Seek(ESeekOrigin, int Offset)	pure;

		virtual bool				IsReady()				const	pure;			// Ready to use
		virtual bool				IsEOF()					const	pure;			// End of stream
		virtual int					GetHash()				const	pure;			// Hash of the source filename or similar
		virtual int					GetSize()				const	pure;			// Size left in stream
		virtual int					GetPosition()			const	pure;			// Position in the stream
		virtual CStaticString		GetFormat()				const	pure;			// Extension of the source filename
		virtual CStaticString		GetDebugName()			const	{ return ""; }	// Source filename for debugging purposes

		template <typename T> T 	Read()							{ T v; Read(v); return v; }
		template <typename T> T 	ReadLE() 						{ T v; ReadLE(v); return v; }
		template <typename T> T 	ReadBE() 						{ T v; ReadBE(v); return v; }

		template <typename T> void 	Read(T &v)						{ Read(&v, sizeof(T)); }
		template <typename T> void 	ReadLE(T &v) 					{ Read(v); ByteSwapLEtoCPU(v); }
		template <typename T> void 	ReadBE(T &v) 					{ Read(v); ByteSwapBEtoCPU(v); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBufferedInputStream
	// Description: None
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CBufferedInputStream : public CInputStream
	{
	public:
		explicit CBufferedInputStream(CInputStream &rStream, int BufferSize = 4*1024);
		virtual ~CBufferedInputStream();

		int				Read(void *pDest, int NumBytes);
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
	// Description: None
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class COutputStream : CNoCopy
	{
	public:
		virtual ~COutputStream() { }

		virtual int					Write(const void *pSrc, int NumBytes)	pure;
		virtual bool				IsReady()						const	pure;
		virtual int					GetPosition()					const	pure;
		virtual CStaticString		GetFormat()						const	pure;	// Extension of the source file or similar

		template <typename T> void	Write(const T &v)						{ Write(&v, sizeof(T)); }
		template <typename T> void	WriteLE(const T &v)						{ T c=v; ByteSwapCPUtoLE(c); Write(c); }
		template <typename T> void	WriteBE(const T &v)						{ T c=v; ByteSwapCPUtoBE(c); Write(c); }
	};
}

#endif
