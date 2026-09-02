// ----------------------------------------------------------------
// File: timer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/system.h>
#include "timer.h"

// ----------------------------------------------------------------
// Function:	FTimer
// Description:	N/A
// ----------------------------------------------------------------
FTimer::FTimer() : m_bStarted(false)
{
	Reset();
}

// ----------------------------------------------------------------
// Function:	~FTimer
// Description:	N/A
// ----------------------------------------------------------------
FTimer::~FTimer()
{
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FTimer::Reset()
{
	m_StartTime = FTime();
	m_StopTime = FTime();
	m_bStarted = false;
}

// ----------------------------------------------------------------
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
void FTimer::Start()
{
	F_ASSERT(m_bStarted == false);

	const FDuration Elapsed = m_StopTime - m_StartTime;
	m_StartTime = FPlatform::GetMonotonicTime() - Elapsed;
	m_bStarted = true;
}

// ----------------------------------------------------------------
// Function:	Restart
// Description:	N/A
// ----------------------------------------------------------------
FDuration FTimer::Restart()
{
	const FDuration Elapsed = GetElapsed();

	Reset();
	Start();

	return Elapsed;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
FDuration FTimer::Stop()
{
	if (m_bStarted)
	{
		m_StopTime = FPlatform::GetMonotonicTime();
		m_bStarted = false;
	}

	return m_StopTime - m_StartTime;
}

// ----------------------------------------------------------------
// Function:	GetElapsed
// Description:	N/A
// ----------------------------------------------------------------
FDuration FTimer::GetElapsed() const
{
	if (m_bStarted)
		return FPlatform::GetMonotonicTime() - m_StartTime;
	else
		return m_StopTime - m_StartTime;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FScopeLogTimer
// Description:	N/A
// ----------------------------------------------------------------
FScopeLogTimer::FScopeLogTimer(const char* pConstructText, const char* pDestructFormatText, FDuration Threshold) : m_pFormatText(pDestructFormatText), m_Threshold(Threshold)
{
	if (pConstructText && *pConstructText != 0)
		FLog::Print(pConstructText);

	FTimer::Start();
}

// ----------------------------------------------------------------
// Function:	~FScopeLogTimer
// Description:	N/A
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
