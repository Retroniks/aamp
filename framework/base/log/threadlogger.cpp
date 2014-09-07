// ----------------------------------------------------------------
// File: threadlogger.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/sys/sys.h>
#include "threadlogger.h"

// ----------------------------------------------------------------
// Function:	FThreadLogger
// Description: N/A
// ----------------------------------------------------------------
FThreadLogger::FThreadLogger(int Supress) : m_ThreadID(FSystem::GetCallingThreadID()), m_Supress(Supress)
{
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FThreadLogger::Clear()
{
	m_Log.Clear();
	m_Warnings.Clear();
	m_Errors.Clear();
}

// ----------------------------------------------------------------
// Function:	OnInfo
// Description: N/A
// ----------------------------------------------------------------
bool FThreadLogger::OnInfo(FThreadID ThreadID, const char* pMessage)
{
	if (ThreadID == m_ThreadID)
	{
		m_Log += pMessage;
		return (m_Supress & SUPRESS_INFO) == 0;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnWarning
// Description: N/A
// ----------------------------------------------------------------
bool FThreadLogger::OnWarning(FThreadID ThreadID, const char* pMessage)
{
	if (ThreadID == m_ThreadID)
	{
		m_Log += pMessage;
		m_Warnings.PushBack(pMessage);
		return (m_Supress & SUPRESS_WARNING) == 0;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnError
// Description: N/A
// ----------------------------------------------------------------
bool FThreadLogger::OnError(FThreadID ThreadID, const char* pMessage)
{
	if (ThreadID == m_ThreadID)
	{
		m_Log += pMessage;
		m_Errors.PushBack(pMessage);
		return (m_Supress & SUPRESS_ERROR) == 0;
	}

	return true;
}
