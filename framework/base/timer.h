// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: timer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include "base.h"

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
	fp32 Stop();
	// Stop, return current time and reset to zero
	fp32 Reset();
	// Return current time
	fp32 GetTime() const;

private:
	fp32 m_StartTime;
	fp32 m_StopTime;
	bool m_bStarted;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScopeTimer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FScopeTimer : public FTimer
{
public:
	FScopeTimer(const char* pName, fp32 Threshold);
	~FScopeTimer();

private:
	const char* m_pName;
	fp32 m_Threshold;
};
