// ----------------------------------------------------------------
// File: lowpassfilter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_LOWPASSFILTER
#define FRAMEWORK_LOWPASSFILTER

#include "../mixereffect.h"

namespace NFramework
{
	//
	// Low-Pass Filter
	//
	class CLowPassFilter : public IMixerEffect
	{
	public:
		CLowPassFilter(int32 Freq);
		~CLowPassFilter();

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool	IsDone(int Position, int Length);

		void	SetCutOffFrequency(int32);

	private:
		int32	m_PrevL;
		int32	m_PrevR;

		fp32	m_A, m_B;
	};
}

#endif
