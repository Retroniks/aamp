// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_delay.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_DELAY
#define FRAMEWORK_AUDIO_DELAY

#include <framework/audio/mixer/mixerdsp.h>

namespace NFramework
{	
	namespace NAudioKit
	{
		//
		// Delay
		//
		class CDelay : public CMixerDSP
		{
		public:
			CDelay(CAudioDevice *, int ms);
			~CDelay();

			void	Reset();
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length);

			void	SetDelayMix(fp32 DelayMix)	{ m_DelayMix = uint8(256 * DelayMix); }
			void	SetFeedback(fp32 Feedback)	{ m_Feedback = uint8(256 * Feedback); }

		private:
			uint8	m_DelayMix;
			uint8	m_Feedback;

			int32	m_BufferIndex;
			int32	m_BufferSize;
			int32*	m_pBuffers[2];
		};
	}
}

#endif
