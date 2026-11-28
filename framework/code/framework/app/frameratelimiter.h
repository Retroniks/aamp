// ----------------------------------------------------------------
// File: frameratelimiter.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/time/time.h>

class FStepInfo;
class FWindow;

// ----------------------------------------------------------------
// Class:		FFrameRateLimiter
// Description:	N/A
// ----------------------------------------------------------------
class FFrameRateLimiter
{
public:
	// Set the maximum frame rate or 0 for no limit
	void SetMaxFPS(float32 FPS);
	// Restart the pacing
	void Reset(const FStepInfo& StepInfo);
	// Sleep until the next frame deadline
	void Wait(const FStepInfo& StepInfo, const FWindow* pWindow);

private:
	// Returns the frame time to pace at
	FDuration GetFrameTime(float64 RefreshRate) const;

private:
	FDuration m_Deadline;
	float32 m_MaxFPS = 0.0f;
};
