// ----------------------------------------------------------------
// File: threadlogger.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "threadlogger.h"

// ----------------------------------------------------------------
// Function:	FThreadLogger
// Description:	N/A
// ----------------------------------------------------------------
FThreadLogger::FThreadLogger(int Suppress) : m_ThreadId(FPlatform::GetCallingThreadId()), m_Suppress(Suppress)
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void FThreadLogger::Clear()
{
	m_Log.Clear();
	m_Warnings.Clear();
	m_Errors.Clear();
}

// ----------------------------------------------------------------
// Function:	OnInfo
// Description:	N/A
// ----------------------------------------------------------------
bool FThreadLogger::OnInfo(const char* pMessage)
{
	if (FPlatform::GetCallingThreadId() == m_ThreadId)
	{
		m_Log += pMessage;
		return (m_Suppress & SUPPRESS_INFO) == 0;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnWarning
// Description:	N/A
// ----------------------------------------------------------------
bool FThreadLogger::OnWarning(const char* pMessage)
{
	if (FPlatform::GetCallingThreadId() == m_ThreadId)
	{
		m_Log += pMessage;
		m_Warnings.PushBack(pMessage);
		return (m_Suppress & SUPPRESS_WARNING) == 0;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnError
// Description:	N/A
// ----------------------------------------------------------------
bool FThreadLogger::OnError(const char* pMessage)
{
	if (FPlatform::GetCallingThreadId() == m_ThreadId)
	{
		m_Log += pMessage;
		m_Errors.PushBack(pMessage);
		return (m_Suppress & SUPPRESS_ERROR) == 0;
	}

	return true;
}
