// ----------------------------------------------------------------
// File: timer.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_TIMER
#define FRAMEWORK_TIMER

#include "base.h"

namespace NFramework
{

	class CTimer
	{
	public:
 		CTimer();
		~CTimer();

		void	Reset();
		fp32	GetElapsedSeconds();

	private:
		uint64	m_StartTime;
		uint64	m_EndTime;
	};

	class CScopeTimer : public CTimer
	{
	public:
		CScopeTimer(const char *pName);
		~CScopeTimer();

	private:
		const char *m_pName;
	};

}

#endif
