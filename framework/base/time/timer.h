// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: timer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "time.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTimer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScopeTimer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FScopeTimer : public FTimer
{
public:
	FScopeTimer(const char* pName, FTime Threshold);
	~FScopeTimer();

private:
	const char* m_pName;
	FTime m_Threshold;
};
