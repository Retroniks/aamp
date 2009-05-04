// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: stepinfo.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_STEPINFO
#define FRAMEWORK_STEPINFO

#include <framework/base/base.h>
#include <framework/base/timer.h>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CStepInfo
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CStepInfo
	{
	public:
		CStepInfo() : m_DeltaTime(0.0f), m_InvDeltaTime(0.0f), m_RunningTime(0.0f) { }

		inline void Reset()
		{
			m_DeltaTime = 0.0f;
			m_InvDeltaTime = 0.0f;
			m_RunningTime = 0.0f;

			m_Timer.Reset();
		}

		inline void Step()
		{
			fp32 dt = m_Timer.GetElapsedTime();
			m_Timer.Reset();

			m_DeltaTime = dt;
			m_InvDeltaTime = 1.0f / dt;
			m_RunningTime += dt;
		}

		inline fp32 GetDeltaTime()			const	{ return m_DeltaTime; }
		inline fp32 GetInvDeltaTime()		const	{ return m_InvDeltaTime; }
		inline fp32 GetInterpolationTime()	const	{ return 0.0f; }
		inline fp32 GetRunningTime()		const	{ return m_RunningTime; }

	private:
		fp32 m_DeltaTime;
		fp32 m_InvDeltaTime;
		fp32 m_RunningTime;

		CTimer m_Timer;
	};
}

#endif
