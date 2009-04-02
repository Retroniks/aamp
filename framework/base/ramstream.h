// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ramstream.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_RAMSTREAM
#define FRAMEWORK_RAMSTREAM

#include "stream.h"

namespace NFramework
{
	class CRAMInputStream : public CInputStream
	{
	public:
		CRAMInputStream(const void *pData, int Size, const char *pFilename = "");
		~CRAMInputStream();

		int				Read(void *pDest, int NumBytes);
		void			Seek(ESeekOrigin, int Offset);

		bool			IsReady()		const	{ return m_pData != 0x0 && m_Size > 0; }
		bool			IsEOF()			const	{ return m_Position >= m_Size; }
		int				GetHash()		const	{ return 0; }
		int				GetSize()		const	{ return m_Size; }
		int				GetPosition()	const	{ return m_Position; }
		CStaticString	GetFormat()		const	{ return m_pFormat; }

	private:
		const int8*		m_pData;
		const char*		m_pFormat;
		int				m_Size;
		int				m_Position;
	};
}

#endif
