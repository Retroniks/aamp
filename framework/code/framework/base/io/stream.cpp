// ----------------------------------------------------------------
// File: stream.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/hash/hash.h>
#include <framework/base/container/string.h>
#include "stream.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// FReader
//

// ----------------------------------------------------------------
// Function:	IsEOF
// Description:	N/A
// ----------------------------------------------------------------
bool FReader::IsEOF() const
{
	return GetPosition() >= GetSize();
}

// ----------------------------------------------------------------
// Function:	ReadTo
// Description:	N/A
// ----------------------------------------------------------------
fint FReader::ReadTo(FWriter& rWriter, fint nBytes)
{
	if (!IsReady() || !rWriter.IsReady())
		return 0;

	uint8 Buffer[4096];
	fint nBytesLeft = nBytes;
	fint nBytesWritten = 0;

	while (nBytesLeft > 0)
	{
		const fint ReadBlockSize = FMin(nBytesLeft, fint(sizeof(Buffer)));
		const fint nBytesRead = Read(Buffer, ReadBlockSize);

		if (nBytesRead == 0)
			break;

		nBytesWritten += rWriter.Write(Buffer, nBytesRead);
		nBytesLeft -= nBytesRead;
	}

	return nBytesWritten;
}

// ----------------------------------------------------------------
// Function:	GetFormatFromFilename
// Description:	N/A
// ----------------------------------------------------------------
uint32 FReader::GetFormatFromFilename(const char* pFilename)
{
	const int ExtensionPosition = FStringTools::FindReverse(pFilename, '.');
	if (ExtensionPosition == -1)
		return F_HASH32_EMPTYSTRING;

	FString Extension = pFilename + ExtensionPosition + 1;
	Extension.MakeLowerCase();

	return FHash32(Extension);
}
