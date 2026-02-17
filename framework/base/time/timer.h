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
	// Stop and return current time
	FTime Stop();
	// Stop, return current time and reset to zero
	FTime Reset();
	// Return current time
	FTime GetTime() const;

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
	FScopeLogTimer(const char* pConstructText, const char* pDestructFormatText, FTime Threshold = FTime());
	~FScopeLogTimer();

private:
	const char* m_pFormatText;
	FTime m_Threshold;
};
