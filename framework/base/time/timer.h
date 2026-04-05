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

	// Stop and reset to zero
	void Reset();
	// Start timer
	void Start();
	// Restart timer and return previous elapsed time
	FDuration Restart();
	// Stop and return elapsed time
	FDuration Stop();
	// Return elapsed time
	FDuration GetElapsed() const;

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
