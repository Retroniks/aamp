// ----------------------------------------------------------------
// File: statefilter.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_STATEFILTER
#define FRAMEWORK_AUDIO_STATEFILTER

#include "../mixereffect.h"

namespace NFramework
{
	namespace NAudioKit
	{
		//
		// State Filter
		//
		class CStateFilter  : public CMixerEffect
		{
		public:
			enum EOutput
			{
				EOutput_Low,
				EOutput_High,
				EOutput_Band,
				EOutput_Notch
			};

			CStateFilter();
			CStateFilter(fp32, EOutput);
			~CStateFilter();

			void	Reset();
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length) { return true; }

			void	SetOutput(EOutput);
			void	SetCutOffFrequency(fp32);
			void	SetResonance(fp32);

		private:
			int8	m_iSelectedOutput;

			int32	m_F, m_Q;
			int32	m_Low[2];
			int32	m_High[2];
			int32	m_Band[2];
			int32	m_Notch[2];
		};
	}
}

#endif
