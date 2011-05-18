// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: file.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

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
	fint			Read(void* pDest, fint nBytes);
	void			Seek(FSeekOrigin, fint Offset);
	void			Close();

	bool			IsReady()			const;
	fint			GetSize()			const;
	fint			GetPosition()		const;
	uint32			GetSourceHash()		const	{ return m_SourceHash; }
	uint32			GetFormatHash()		const	{ return m_FormatHash; }
	FStaticString	GetDebugName()		const;

private:
	void*			m_pHandle;
	fint			m_Size;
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

	fint			Write(const void* pSrc, fint nBytes);
	void			Flush();

	bool			IsReady()		const;
	fint			GetPosition()	const;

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
