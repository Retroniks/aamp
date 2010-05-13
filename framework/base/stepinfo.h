// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stepinfo.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STEPINFO
#define FRAMEWORK_STEPINFO

#include <framework/base/base.h>
#include <framework/base/timer.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStepInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStepInfo
{
public:
	FStepInfo() : m_dT(0.0f), m_dTRcp(0.0f), m_Time(0.0f) { }

	inline void Reset()
	{
		m_dT = 0.0f;
		m_dTRcp = 0.0f;
		m_Time = 0.0f;

		m_Timer.Reset();
	}

	inline void Step()
	{
		fp32 dt = m_Timer.GetElapsedTime();
		m_Timer.Reset();

		m_dT = dt;
		m_dTRcp = 1.0f / dt;
		m_Time += dt;
	}

public:
	fp32 m_dT;
	fp32 m_dTRcp;
	fp32 m_Time;

private:
	CTimer m_Timer;
};

#endif
