// ----------------------------------------------------------------
// File: file.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_FILE
#define FRAMEWORK_FILE

#include "stream.h"

#ifndef CONF_RELEASE
#include "string.h"
#endif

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
		CStaticString	GetDebugName()	const;

	private:
		int				m_Size;
		int				m_Hash;
		char			m_Format[16];
		void*			m_pHandle;

#ifndef CONF_RELEASE
		CString			m_Filename;
#endif
	};

	// Buffered File Input Stream
	class CBufferedFileReader : public CBufferedInputStream
	{
	public:
		CBufferedFileReader();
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
		CFileWriter(const CString &Filename);
		~CFileWriter();

		bool			Open(const char *pFilename);
		bool			Open(const CString &Filename);
		int				Write(const void *pSrc, int NumBytes);
		int				Write(const char *pString, bool WriteNullTermination);
		void			Close();

		bool			IsReady()		const;
		int				GetPosition()	const;
		CStaticString	GetFormat()		const;

	private:
		char			m_Format[16];
		void*			m_pHandle;
	};
}

#endif
