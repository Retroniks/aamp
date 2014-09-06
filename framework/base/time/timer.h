// ----------------------------------------------------------------
// File: timer.h
//
// Copyright (C) Markus Buretorp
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
	FScopeLogTimer(const char* pConstructText, const char* pDestructText, FTime Threshold = 0.0);
	~FScopeLogTimer();

private:
	const char* m_pDestructText;
	FTime m_Threshold;
};
