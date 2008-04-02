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
	class CString;

	// File Input Stream
	class CFileReader : public CInputStream
	{
	public:
		CFileReader();
		CFileReader(const char *pFilename);
		CFileReader(const CString &Filename);
		~CFileReader();

		bool			Open(const char *pFilename);
		bool			Open(const CString &Filename);
		int				Read(void *pDest, int NumBytes);
		void			Seek(ESeekOrigin, int Offset);
		void			Close();

		bool			IsReady()		const;
		bool			IsEOF()			const;
		int				GetHash()		const;
		int				GetSize()		const;
		int				GetPosition()	const;
		CStaticString	GetFormat()		const;

	private:
		void			GetFormatFromFilename(const char *pFilename);

	private:
		int				m_Size;
		int				m_Hash;
		char			m_Format[16];
		void*			m_pHandle;
	};

	// Buffered File Input Stream
	class CBufferedFileReader : public CBufferedInputStream
	{
	public:
		CBufferedFileReader(const char *pFilename);
		CBufferedFileReader(const CString &Filename);

		bool			Open(const char *pFilename);
		bool			Open(const CString &Filename);
		void			Close();

	private:
		CFileReader 	m_File;
	};

	// File Output Stream
	class CFileWriter : public COutputStream
	{
	public:
		CFileWriter();
		CFileWriter(const char *pFilename);
		~CFileWriter();

		bool			Open(const char *pFilename);
		int				Write(const void *pSrc, int NumBytes);
		void			Close();

		bool			IsReady()		const;
		int				GetPosition()	const;

	private:
		void*			m_pHandle;
	};
}

#endif
