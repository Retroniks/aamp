// ----------------------------------------------------------------
// File: file.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/system/filesystem.h>
#include "stream.h"
#include "string.h"

class FString;

// ----------------------------------------------------------------
// Class:		FFileReader
// Description: N/A
// ----------------------------------------------------------------
class FFileReader : public FInputStream
{
	F_DISALLOW_COPY_AND_ASSIGN(FFileReader);

public:
	FFileReader();
	FFileReader(const char* pFilename);
	FFileReader(const FString& Filename);
	~FFileReader();

	bool Open(const FString& Filename);
	void Close();

	virtual fint Read(void* pDest, fint nBytes) override;
	virtual bool Seek(FSeekOrigin, fint Offset) override;

	virtual bool IsReady() const override { return m_hFile != F_FILE_INVALID_HANDLE; }
	virtual fint GetSize() const override { return m_Size; }
	virtual fint GetPosition() const override;
	virtual uint32 GetSourceHash() const override { return m_SourceHash; }
	virtual uint32 GetFormatHash() const override { return m_FormatHash; }
	virtual FStaticString GetDebugName() const override { return m_Filename.GetPtr(); }

private:
	FFileHandle m_hFile;
	fint m_Size;
	uint32 m_SourceHash;
	uint32 m_FormatHash;
	FString m_Filename;
};

// ----------------------------------------------------------------
// Class:		FBlockFileReader
// Description: N/A
// ----------------------------------------------------------------
class FBlockFileReader : public FBlockReader
{
public:
	FBlockFileReader();
	FBlockFileReader(const FString& Filename);

	bool Open(const FString& Filename);
	void Close();

private:
	FFileReader m_File;
};

// ----------------------------------------------------------------
// Class:		FFileWriter
// Description: N/A
// ----------------------------------------------------------------
class FFileWriter : public FOutputStream
{
	F_DISALLOW_COPY_AND_ASSIGN(FFileWriter);

public:
	FFileWriter();
	FFileWriter(const char* pFilename);
	FFileWriter(const FString& Filename);
	~FFileWriter();

	bool Open(const FString& Filename);
	void Close();

	virtual fint Write(const void* pSrc, fint nBytes) override;
	virtual void Seek(FSeekOrigin, fint Offset) override;
	virtual void Flush() override;

	virtual bool IsReady() const override;
	virtual fint GetPosition()	const override;

private:
	FFileHandle m_hFile;
};

// ----------------------------------------------------------------
// Class:		FBlockFileWriter
// Description: N/A
// ----------------------------------------------------------------
class FBlockFileWriter : public FBlockWriter
{
public:
	FBlockFileWriter();
	FBlockFileWriter(const FString& Filename);
	~FBlockFileWriter();

	bool Open(const FString& Filename);
	void Close();

private:
	FFileWriter m_File;
};
