// ----------------------------------------------------------------
// File: file.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FILE
#define FRAMEWORK_FILE

#include "stream.h"

namespace NFramework
{
	// File Input Stream
	class CFileReader : public CInputStream
	{
	public:
		CFileReader();
		CFileReader(const char *pFilename);
		~CFileReader();

		bool	Open(const char *pFilename);
		int		Read(void *pDest, int NumBytes);
		void	Seek(ESeekOrigin, int Offset);
		void	Close();

		bool	IsReady()		const;
		bool	IsEOF()			const;
		int		GetSize()		const;
		int		GetPosition()	const;

	private:
		void*	m_pHandle;
		int		m_Size;
	};

	// Buffered File Input Stream
	class CBufferedFileReader : public CBufferedInputStream
	{
	public:
		CBufferedFileReader(const char *pFilename);

		bool	Open(const char *pFilename);
		void	Close();

	private:
		CFileReader m_File;
	};

	// File Output Stream
	class CFileWriter : public COutputStream
	{
	public:
	};
}

#endif
