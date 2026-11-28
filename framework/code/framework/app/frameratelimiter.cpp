// ----------------------------------------------------------------
// File: frameratelimiter.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/platform.h>
#include <framework/base/time/stepinfo.h>
#include "frameratelimiter.h"
#include "window.h"

constexpr float64 VSYNC_HEADROOM = 0.01;

// ----------------------------------------------------------------
// Function:	SetMaxFPS
// Description:	N/A
// ----------------------------------------------------------------
void FFrameRateLimiter::SetMaxFPS(float32 FPS)
{
	m_MaxFPS = FMax(FPS, 0.0f);
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	N/A
// ----------------------------------------------------------------
void FFrameRateLimiter::Reset(const FStepInfo& StepInfo)
{
	m_Deadline = StepInfo.GetElapsed();
}

// ----------------------------------------------------------------
// Function:	Wait
// Description:	N/A
// ----------------------------------------------------------------
void FFrameRateLimiter::Wait(const FStepInfo& StepInfo, const FWindow* pWindow)
{
	const FDuration Now = StepInfo.GetElapsed();
	if (m_MaxFPS > 0.0f)
	{
		const float64 RefreshRate = pWindow != nullptr ? float64(pWindow->GetDisplayRefreshRate()) : 0.0;
		const FDuration FrameTime = GetFrameTime(RefreshRate);
		m_Deadline += FrameTime;

		// More than a frame behind restarts
		if (Now - m_Deadline > FrameTime)
			m_Deadline = Now;

		const FDuration TimeLeft = m_Deadline - Now;
		if (TimeLeft.IsPositive())
			FPlatform::ThreadSleep(TimeLeft);
	}
	else
	{
		m_Deadline = Now;
	}
}

// ----------------------------------------------------------------
// Function:	GetFrameTime
// Description:	N/A
// ----------------------------------------------------------------
FDuration FFrameRateLimiter::GetFrameTime(float64 RefreshRate) const
{
	float64 FPS = float64(m_MaxFPS);

	// Adjust FPS near refresh rate to avoid missing vblank
	if (FPS >= RefreshRate * (1.0 - VSYNC_HEADROOM))
		FPS = FMax(FPS, RefreshRate / (1.0 - VSYNC_HEADROOM));

	return FDuration::FromSecondsF64(1.0 / FPS);
}
