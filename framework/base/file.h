// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: file.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FILE_H
#define FRAMEWORK_FILE_H

#include "stream.h"
#include "string.h"

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFileReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFileReader : public FInputStream
{
public:
	FFileReader();
	FFileReader(const char* pFilename);
	FFileReader(const FString& Filename);
	~FFileReader();

	bool			Open(const FString& Filename);
	int				Read(void* pDest, int nBytes);
	void			Seek(FSeekOrigin, int Offset);
	void			Close();

	bool			IsReady()			const;
	int				GetSize()			const;
	int				GetPosition()		const;
	uint32			GetSourceHash()		const	{ return m_SourceHash; }
	uint32			GetFormatHash()		const	{ return m_FormatHash; }
	FStaticString	GetDebugName()		const;

private:
	void*			m_pHandle;
	int32			m_Size;
	uint32			m_SourceHash;
	uint32			m_FormatHash;

	FString			m_Filename;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBlockFileReader
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBlockFileReader : public FBlockReader
{
public:
	FBlockFileReader();
	FBlockFileReader(const FString& Filename);

	bool			Open(const FString& Filename);
	void			Close();

private:
	FFileReader 	m_File;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFileWriter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFileWriter : public FOutputStream
{
public:
	FFileWriter();
	FFileWriter(const char* pFilename);
	FFileWriter(const FString& Filename);
	~FFileWriter();

	bool			Open(const FString& Filename);
	void			Close();

	int				Write(const void* pSrc, int nBytes);
	void			Flush();

	bool			IsReady()		const;
	int				GetPosition()	const;

private:
	void*			m_pHandle;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FBlockFileWriter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FBlockFileWriter : public FBlockWriter
{
public:
	FBlockFileWriter();
	FBlockFileWriter(const FString& Filename);
	~FBlockFileWriter();

	bool			Open(const FString& Filename);
	void			Close();

private:
	FFileWriter 	m_File;
};

#endif
