// ----------------------------------------------------------------
// File: timer.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "time.h"

// ----------------------------------------------------------------
// Class:		FTimer
// Description: N/A
// ----------------------------------------------------------------
class FTimer
{
public:
	FTimer();
	~FTimer();

	// Start timer
	void Start();
	// Stop and return elapsed time
	FDuration Stop();
	// Stop, return elapsed time and reset to zero
	FDuration Reset();
	// Return elapsed time
	FDuration GetTime() const;

private:
	FTime m_StartTime;
	FTime m_StopTime;
	bool m_bStarted;
};

// ----------------------------------------------------------------
// Class:		FScopeLogTimer
// Description: N/A
// ----------------------------------------------------------------
class FScopeLogTimer : public FTimer
{
public:
	FScopeLogTimer(const char* pConstructText, const char* pDestructFormatText, FDuration Threshold = FDuration());
	~FScopeLogTimer();

private:
	const char* m_pFormatText;
	FDuration m_Threshold;
};
