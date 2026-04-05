// ----------------------------------------------------------------
// File: stepinfo.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/time/timer.h>

// ----------------------------------------------------------------
// Class:		FStepInfo
// Description: N/A
// ----------------------------------------------------------------
class FStepInfo
{
public:
	// Reset to default
	void Reset();
	// Step frame
	void Step();

	// Returns the elapsed time since reset
	FDuration GetElapsed() const { return m_Timer.GetElapsed(); }
	// Returns the delta time in seconds
	float32 GetDeltaTime() const { return float32(m_dT); }
	// Returns the delta time in seconds
	float64 GetDeltaTime64() const { return m_dT; }
	// Returns the delta time reciprocal
	float32 GetDeltaTimeRcp() const { return float32(m_dTRcp); }
	// Returns the delta time reciprocal
	float64 GetDeltaTimeRcp64() const { return m_dTRcp; }
	// Returns the frame number
	uint32 GetFrame() const { return m_Frame; }

private:
	FTimer m_Timer;
	FTimer m_FrameTimer;
	float64 m_dT = 0.0;
	float64 m_dTRcp = 0.0;
	uint32 m_Frame = 0;
};

// ----------------------------------------------------------------
// Function:	Reset
// Description: N/A
// ----------------------------------------------------------------
inline void FStepInfo::Reset()
{
	m_dT = 0.0;
	m_dTRcp = 0.0;
	m_Frame = 0;

	m_Timer.Reset();
	m_FrameTimer.Reset();
	m_Timer.Start();
	m_FrameTimer.Start();
}

// ----------------------------------------------------------------
// Function:	Step
// Description: N/A
// ----------------------------------------------------------------
inline void FStepInfo::Step()
{
	const float64 DeltaTime = m_FrameTimer.Restart().ToSeconds();

	m_dT = DeltaTime;
	m_dTRcp = 1.0 / FMax(DeltaTime, 1e-6);
	m_Frame++;
}
