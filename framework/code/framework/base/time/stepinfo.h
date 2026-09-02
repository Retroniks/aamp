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
// Description:	N/A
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
	FDuration GetDeltaTime() const { return m_DeltaTime; }
	// Returns the delta time in seconds as 32-bit float
	float32 GetDeltaTime32() const { return float32(m_DeltaTime64); }
	// Returns the delta time in seconds as 64-bit float
	float64 GetDeltaTime64() const { return m_DeltaTime64; }
	// Returns the delta time reciprocal as 32-bit float
	float32 GetDeltaTimeRcp32() const { return float32(m_DeltaTimeRcp64); }
	// Returns the delta time reciprocal as 64-bit float
	float64 GetDeltaTimeRcp64() const { return m_DeltaTimeRcp64; }
	// Returns the frame number
	uint32 GetFrame() const { return m_Frame; }

private:
	FTimer m_Timer;
	FTimer m_FrameTimer;
	FDuration m_DeltaTime;
	float64 m_DeltaTime64 = 0.0;
	float64 m_DeltaTimeRcp64 = 0.0;
	uint32 m_Frame = 0;
};

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
inline void FStepInfo::Reset()
{
	m_DeltaTime64 = 0.0;
	m_DeltaTimeRcp64 = 0.0;
	m_Frame = 0;

	m_Timer.Reset();
	m_FrameTimer.Reset();
	m_Timer.Start();
	m_FrameTimer.Start();
}

// ----------------------------------------------------------------
// Function:	Step
// Description:	N/A
// ----------------------------------------------------------------
inline void FStepInfo::Step()
{
	m_DeltaTime = m_FrameTimer.Restart();
	m_DeltaTime64 = m_DeltaTime.ToSecondsF64();
	m_DeltaTimeRcp64 = 1.0 / FMax(m_DeltaTime64, 1e-6);
	m_Frame++;
}
