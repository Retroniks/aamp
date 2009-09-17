// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: file.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FILE
#define FRAMEWORK_FILE

#include "stream.h"

#ifndef D_CONF_RELEASE
#include "string.h"
#endif

namespace NFramework
{
	class CString;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFileReader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CFileReader : public CInputStream
	{
	public:
		CFileReader();
		CFileReader(const char *pFilename);
		CFileReader(const CString &Filename);
		~CFileReader();

		bool			Open(const char *pFilename);
		bool			Open(const CString &Filename);
		int				Read(void *pDest, int nBytes);
		void			Seek(ESeekOrigin, int Offset);
		void			Close();

		bool			IsReady()			const;
		int				GetSize()			const;
		int				GetPosition()		const;
		int32			GetSourceHash()		const	{ return m_SourceHash; }
		int32			GetFormatHash()		const	{ return m_FormatHash; }
		CStaticString	GetDebugName()		const;

	private:
		void*			m_pHandle;
		int32			m_Size;
		int32			m_SourceHash;
		int32			m_FormatHash;

#ifndef D_CONF_RELEASE
		CString			m_Filename;
#endif
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CBufferedFileReader
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFileWriter
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CFileWriter : public COutputStream
	{
	public:
		CFileWriter();
		CFileWriter(const char *pFilename);
		CFileWriter(const CString &Filename);
		~CFileWriter();

		bool			Open(const char *pFilename);
		bool			Open(const CString &Filename);
		int				Write(const void *pSrc, int nBytes);
		int				Write(const char *pString, bool bNullTerminate = false);
		void			Close();

		bool			IsReady()		const;
		int				GetPosition()	const;

	private:
		void*			m_pHandle;
	};
}

#endif
