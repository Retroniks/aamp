// ----------------------------------------------------------------
// File: timer.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "system.h"
#include "log.h"
#include "timer.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTimer::CTimer()
{
	Reset();
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CTimer::~CTimer()
{
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CTimer::Reset()
{
	m_StartTime = GetTickCount();
}

// ----------------------------------------------------------------
// Name:		GetElapsedSeconds
// Description: None
// ----------------------------------------------------------------
fp32 CTimer::GetElapsedSeconds()
{
	m_EndTime = GetTickCount();
	return fp32(m_EndTime - m_StartTime) / fp32(GetTickFreq());
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CScopeTimer::CScopeTimer(const char *pName) : m_pName(pName)
{
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CScopeTimer::~CScopeTimer()
{
	CLog::Write("%s: %.02f ms\n", m_pName, GetElapsedSeconds() * 1000.0f);
}
