// ----------------------------------------------------------------
// File: timer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _FRAMEWORK_TIMER_
#define _FRAMEWORK_TIMER_

#include <foo/base/base.h>

namespace NFramework
{

	//
	// Timer
	//
	class CTimer
	{
	public:
 		CTimer();
		~CTimer();

		void			Reset();
		fp32			GetElapsedSeconds_fp32();
		fp64			GetElapsedSeconds_fp64();

	private:
		uint64			m_StartTime;
		uint64			m_EndTime;
	};

}

#endif
