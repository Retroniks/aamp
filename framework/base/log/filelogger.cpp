// ----------------------------------------------------------------
// File: filelogger.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "filelogger.h"

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FFileLogger::Open(const FString& Filename)
{
	return m_File.Open(Filename);
}

// ----------------------------------------------------------------
// Function:	WriteToFile
// Description:	N/A
// ----------------------------------------------------------------
void FFileLogger::WriteToFile(const char* pMessage)
{
	m_File.Write(pMessage, FStringTools::Length(pMessage));
	m_File.Flush();
}
