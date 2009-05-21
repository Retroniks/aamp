// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_equalizer.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_EQUALIZER
#define FRAMEWORK_AUDIO_EQUALIZER

#include "dsp_statefilter.h"

namespace NFramework
{
	namespace NAudioKit
	{
		//
		// 10-Band Equalizer
		//
		class CEqualizer  : public CMixerDSP
		{
		public:
			CEqualizer(CAudioDevice *);
			~CEqualizer();

			void			Reset();
			void			Process(int32 Input, int32 &rOutput);
			void			Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool			IsDone(int Position, int Length) { return true; }

			void			SetBandGain(int Index, int Level);

		private:
			int16			m_aBandGain[10]; // -256 - 256
			CStateFilter*	m_aBand[10];
		};
	}
}

#endif
