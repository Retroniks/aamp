// ----------------------------------------------------------------
// File: chamberlinfilter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_LOWPASSFILTER
#define FRAMEWORK_LOWPASSFILTER

#include "../mixereffect.h"

namespace NFramework
{
	//
	// Chamberlin Filter
	//
	class CChamberlinFilter  : public IMixerEffect
	{
	public:
		enum EOutput
		{
			EOutput_Low,
			EOutput_High,
			EOutput_Band,
			EOutput_Notch
		};

		CChamberlinFilter();
		CChamberlinFilter(fp32, EOutput);
		~CChamberlinFilter();

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool	IsDone(int Position, int Length) { return true; }

		void	SetOutput(EOutput);
		void	SetCutOffFrequency(fp32);

	private:
		int8	m_iSelectedOutput;

		int32	f;
		int32	m_Low[2];
		int32	m_High[2];
		int32	m_Band[2];
		int32	m_Notch[2];
	};
}

#endif
