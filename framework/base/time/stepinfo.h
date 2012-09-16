// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stepinfo.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/time/timer.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStepInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStepInfo
{
public:
	FStepInfo() : m_dT(0.0f), m_dTRcp(0.0f) { }

	void Reset()
	{
		m_dT = 0.0f;
		m_dTRcp = 0.0f;
		m_Frame = 0;

		m_Timer.Reset();
		m_FrameTimer.Reset();
	}

	void Step()
	{
		fp32 dt = (fp32)m_FrameTimer.Reset();
		m_FrameTimer.Start();
		m_Frame++;

		m_dT = dt;
		m_dTRcp = 1.0f / FMax(dt, 1e-6f);
	}

	FTime GetTime() const { return m_Timer.GetTime(); }
	fp32 GetDeltaTime() const { return m_dT; }
	fp32 GetDeltaTimeRcp() const { return m_dTRcp; }

	int32 GetFrame() const { return m_Frame; }

private:
	FTimer m_Timer;
	FTimer m_FrameTimer;

	int32 m_Frame;

	fp32 m_dT;
	fp32 m_dTRcp;
};
