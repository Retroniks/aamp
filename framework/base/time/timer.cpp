// ----------------------------------------------------------------
// File: timer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "timer.h"

// ----------------------------------------------------------------
// Function:	FTimer
// Description: N/A
// ----------------------------------------------------------------
FTimer::FTimer() : m_bStarted(false)
{
	Reset();
}

// ----------------------------------------------------------------
// Function:	~FTimer
// Description: N/A
// ----------------------------------------------------------------
FTimer::~FTimer()
{
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
void FTimer::Start()
{
	F_ASSERT(!m_bStarted);
	m_bStarted = true;

	const auto ElapsedTime = m_StopTime - m_StartTime;
	m_StartTime = FSystem::GetTime() - ElapsedTime;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
FDuration FTimer::Stop()
{
	if (m_bStarted)
	{
		m_StopTime = FSystem::GetTime();
		m_bStarted = false;
	}
	return m_StopTime - m_StartTime;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
FDuration FTimer::Reset()
{
	FDuration Time = Stop();
	m_StartTime = m_StopTime = FTime();
	return Time;
}

// ----------------------------------------------------------------
// Function:	GetTime
// Description: N/A
// ----------------------------------------------------------------
FDuration FTimer::GetTime() const
{
	if (m_bStarted)
		return FSystem::GetTime() - m_StartTime;
	else
		return m_StopTime - m_StartTime;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FScopeLogTimer
// Description: N/A
// ----------------------------------------------------------------
FScopeLogTimer::FScopeLogTimer(const char* pConstructText, const char* pDestructFormatText, FDuration Threshold) : m_pFormatText(pDestructFormatText), m_Threshold(Threshold)
{
	if (pConstructText && *pConstructText != 0)
		FLog::Print(pConstructText);

	FTimer::Start();
}

// ----------------------------------------------------------------
// Function:	~FScopeLogTimer
// Description: N/A
// ----------------------------------------------------------------
FScopeLogTimer::~FScopeLogTimer()
{
	const FDuration ElapsedTime = FTimer::Stop();
	if (ElapsedTime > m_Threshold)
	{
		const FString TimeStr = FStringTools::FormatDurationAutomatic(ElapsedTime);
		FLog::Print(m_pFormatText, TimeStr.GetPtr());
	}
}
