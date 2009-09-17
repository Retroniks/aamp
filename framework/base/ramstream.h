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
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CInputStream
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CRAMInputStream : public CInputStream
	{
	public:
		CRAMInputStream(const void *pData, int Size, const char *pSource = "");
		~CRAMInputStream();

		int				Read(void *pDest, int nBytes);
		void			Seek(ESeekOrigin, int Offset);

		bool			IsReady()		const	{ return m_pData != 0x0 && m_Size > 0; }
		int				GetSize()		const	{ return m_Size; }
		int				GetPosition()	const	{ return m_Position; }
		int32			GetSourceHash()	const	{ return m_SourceHash; }
		int32			GetFormatHash()	const	{ return m_FormatHash; }

	private:
		const int8*		m_pData;
		int32			m_Size;
		int32			m_Position;
		int32			m_SourceHash;
		int32			m_FormatHash;
	};
}

#endif
