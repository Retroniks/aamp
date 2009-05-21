// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_chaineffect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_CHAINEFFECT
#define FRAMEWORK_AUDIO_CHAINEFFECT

#include <framework/base/array.h>
#include <framework/audio/mixer/mixerdsp.h>

namespace NFramework
{
	namespace NAudioKit
	{
		//
		// Chain Effect
		//
		class CChainEffect : public CMixerDSP
		{
		public:
			void	Reset();
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length);

			void	AddEffect(CMixerDSP *);

		private:
			TArray<CMixerDSP*> m_Effects;
		};
	}
}

#endif
