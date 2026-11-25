// ----------------------------------------------------------------
// File: streamutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include "stream.h"
#include "streamutil.h"

// ----------------------------------------------------------------
// Function:	ReadBOM
// Description:	N/A
// ----------------------------------------------------------------
FByteOrderMark FStreamUtil::ReadBOM(FReader& rStream)
{
	uint8 aBytes[4] = {};

	const fint Position = rStream.GetPosition();
	const fint nRead = rStream.Read(aBytes, sizeof(aBytes));

	FByteOrderMark Mark = FByteOrderMark::NONE;
	fint Length = 0;

	// Four byte marks are tested first, since UTF-16 LE is a prefix of UTF-32 LE
	if (nRead >= 4 && aBytes[0] == 0xFF && aBytes[1] == 0xFE && aBytes[2] == 0x00 && aBytes[3] == 0x00)
	{
		Mark = FByteOrderMark::UTF32_LE;
		Length = 4;
	}
	else if (nRead >= 4 && aBytes[0] == 0x00 && aBytes[1] == 0x00 && aBytes[2] == 0xFE && aBytes[3] == 0xFF)
	{
		Mark = FByteOrderMark::UTF32_BE;
		Length = 4;
	}
	else if (nRead >= 3 && aBytes[0] == 0xEF && aBytes[1] == 0xBB && aBytes[2] == 0xBF)
	{
		Mark = FByteOrderMark::UTF8;
		Length = 3;
	}
	else if (nRead >= 2 && aBytes[0] == 0xFF && aBytes[1] == 0xFE)
	{
		Mark = FByteOrderMark::UTF16_LE;
		Length = 2;
	}
	else if (nRead >= 2 && aBytes[0] == 0xFE && aBytes[1] == 0xFF)
	{
		Mark = FByteOrderMark::UTF16_BE;
		Length = 2;
	}

	rStream.Seek(FSeekOrigin::BEGIN, Position + Length);

	return Mark;
}

// ----------------------------------------------------------------
// Function:	ReadLine
// Description:	Read a line from the stream and report whether anything was read
// ----------------------------------------------------------------
bool FStreamUtil::ReadLine(FReader& rStream, FString& rString)
{
	char Char = 0;
	rString.Clear();

	if (rStream.IsEOF())
		return false;

	while (!rStream.IsEOF() && Char != '\n')
	{
		rStream.ReadNE(Char);

		if (Char != 0 && Char != '\n' && Char != '\r')
			rString += Char;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ReadStream
// Description:	N/A
// ----------------------------------------------------------------
void FStreamUtil::ReadStream(FReader& rStream, FString& rString)
{
	const fint Size = rStream.GetSize() - rStream.GetPosition();

	rString.SetLength((int)Size);
	rStream.Read(rString.GetPtr(), Size);
}

// ----------------------------------------------------------------
// Function:	ReadStreamAsText
// Description:	N/A
// ----------------------------------------------------------------
void FStreamUtil::ReadStreamAsText(FReader& rStream, FString& rString)
{
	FString Line;
	rString.Clear();

	while (ReadLine(rStream, Line))
	{
		rString += Line;
		rString += '\n';
	}
}

// ----------------------------------------------------------------
// Function:	WriteLine
// Description:	N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteLine(FWriter& rStream, const FString& String)
{
	WriteString(rStream, String);
	WriteNewLine(rStream);
}

// ----------------------------------------------------------------
// Function:	WriteString
// Description:	N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteString(FWriter& rStream, const char* pString)
{
	rStream.Write(pString, FStringTools::Length(pString));
}

// ----------------------------------------------------------------
// Function:	WriteString
// Description:	N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteString(FWriter& rStream, const FString& String)
{
	rStream.Write(String.GetPtr(), String.GetLength());
}

// ----------------------------------------------------------------
// Function:	WriteNewLine
// Description:	N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteNewLine(FWriter& rStream)
{
	rStream.WriteNE('\n');
}
