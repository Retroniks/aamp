// ----------------------------------------------------------------
// File: streamutil.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/string.h>
#include "stream.h"
#include "streamutil.h"

// ----------------------------------------------------------------
// Function:	ReadLine
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::ReadLine(FReader& rStream, FString& rString)
{
	char Char = 0;
	rString.Clear();

	while (!rStream.IsEOF() && Char != '\n')
	{
		rStream.ReadNE(Char);

		if (Char != 0 && Char != '\n' && Char != '\r')
			rString += Char;
	}
}

// ----------------------------------------------------------------
// Function:	ReadStream
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::ReadStream(FReader& rStream, FString& rString)
{
	const fint Size = rStream.GetSize() - rStream.GetPosition();

	rString.SetLength((int)Size);
	rStream.Read(rString.GetPtr(), Size);
}

// ----------------------------------------------------------------
// Function:	ReadStreamAsText
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::ReadStreamAsText(FReader& rStream, FString& rString)
{
	FString Line;
	rString.Clear();

	while (!rStream.IsEOF())
	{
		ReadLine(rStream, Line);
		rString += Line;
		rString += '\n';
	}
}

// ----------------------------------------------------------------
// Function:	WriteLine
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteLine(FWriter& rStream, const FString& String)
{
	WriteString(rStream, String);
	WriteNewLine(rStream);
}

// ----------------------------------------------------------------
// Function:	WriteString
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteString(FWriter& rStream, const char* pString)
{
	rStream.Write(pString, FStringTools::Length(pString));
}

// ----------------------------------------------------------------
// Function:	WriteString
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteString(FWriter& rStream, const FString& String)
{
	rStream.Write(String.GetPtr(), String.GetLength());
}

// ----------------------------------------------------------------
// Function:	WriteNewLine
// Description: N/A
// ----------------------------------------------------------------
void FStreamUtil::WriteNewLine(FWriter& rStream)
{
	rStream.WriteNE('\n');
}
