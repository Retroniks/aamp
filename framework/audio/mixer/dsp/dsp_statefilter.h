// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_statefilter.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_STATEFILTER
#define FRAMEWORK_AUDIO_STATEFILTER

#include <framework/audio/mixer/mixerdsp.h>

namespace NFramework
{
	namespace NAudioKit
	{
		//
		// State Filter
		//
		class CStateFilter  : public CMixerDSP
		{
		public:
			enum EFilter
			{
				FILTER_LOWPASS,
				FILTER_HIGHPASS,
				FILTER_BANDPASS,
				FILTER_NOTCH
			};

			CStateFilter(CAudioDevice *);
			CStateFilter(CAudioDevice *, fp32 CutOffFrequency, EFilter Filter);
			~CStateFilter();

			void	Reset();
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length) { return true; }

			void	SetFilter(EFilter);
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
