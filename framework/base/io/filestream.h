// ----------------------------------------------------------------
// File: filestream.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/system/filesystem.h>
#include <framework/base/container/string.h>
#include "stream.h"
#include "blockstream.h"

// ----------------------------------------------------------------
// Class:		FFileReader
// Description:	N/A
// ----------------------------------------------------------------
class FFileReader final : public FReader
{
	F_DELETE_COPY_MOVE_ASSIGN(FFileReader);

public:
	// Default constructor
	FFileReader();
	// Open file by name (C string)
	FFileReader(const char* pFilename);
	// Open file by name
	FFileReader(const FString& Filename);
	// Destruct
	~FFileReader();

	// Open a file for reading
	bool Open(const FString& Filename);
	// Close the file
	void Close();

	// Read data and returns the number of bytes read
	virtual fint Read(void* pDest, fint nBytes) override final;
	// Seek
	virtual bool Seek(FSeekOrigin, fint Offset) override final;

	// Ready to use
	virtual bool IsReady() const override final { return m_hFile != F_FILE_INVALID_HANDLE; }
	// Size of the file in bytes
	virtual fint GetSize() const override final { return m_Size; }
	// Position in the stream
	virtual fint GetPosition() const override final;
	// Hash of the extension of the source filename
	virtual uint32 GetFormatHash() const override final { return m_FormatHash; }
	// Source filename for debugging purposes
	virtual FStaticString GetDebugName() const override final { return m_Filename.GetPtr(); }

private:
	FFileHandle m_hFile;
	fint m_Size;
	uint32 m_FormatHash;
	FString m_Filename;
};

// ----------------------------------------------------------------
// Class:		FBlockFileReader
// Description:	N/A
// ----------------------------------------------------------------
class FBlockFileReader : public FBlockReader
{
public:
	// Default constructor
	FBlockFileReader();
	// Open file by name
	FBlockFileReader(const FString& Filename);

	// Open a file for reading
	bool Open(const FString& Filename);
	// Close the file
	void Close();

private:
	FFileReader m_File;
};

// ----------------------------------------------------------------
// Class:		FFileWriter
// Description:	N/A
// ----------------------------------------------------------------
class FFileWriter final : public FWriter
{
	F_DELETE_COPY_MOVE_ASSIGN(FFileWriter);

public:
	// Default constructor
	FFileWriter();
	// Open file by name
	FFileWriter(const FString& Filename);
	// Destruct
	~FFileWriter();

	// Open a file for writing
	bool Open(const FString& Filename);
	// Close the file
	void Close();

	// Write data
	virtual fint Write(const void* pSrc, fint nBytes) override final;
	// Seek
	virtual void Seek(FSeekOrigin, fint Offset) override final;
	// Flush data
	virtual void Flush() override final;

	// Ready to use
	virtual bool IsReady() const override final;
	// Position in the stream
	virtual fint GetPosition()	const override final;

private:
	FFileHandle m_hFile;
};

// ----------------------------------------------------------------
// Class:		FBlockFileWriter
// Description:	N/A
// ----------------------------------------------------------------
class FBlockFileWriter : public FBlockWriter
{
public:
	// Default constructor
	FBlockFileWriter();
	// Open file by name
	FBlockFileWriter(const FString& Filename);
	// Destruct
	~FBlockFileWriter();

	// Open a file for writing
	bool Open(const FString& Filename);
	// Close the file
	void Close();

private:
	FFileWriter m_File;
};
