// ----------------------------------------------------------------
// File: chaineffect.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_AUDIO_CHAINEFFECT
#define FRAMEWORK_AUDIO_CHAINEFFECT

#include <framework/base/vector.h>
#include "../mixereffect.h"

namespace NFramework
{
	namespace NAudioKit
	{
		//
		// Chain Effect
		//
		class CChainEffect : public CMixerEffect
		{
		public:
			void	Reset();
			void	Process(int32 Input, int32 &rOutput);
			void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
			bool	IsDone(int Position, int Length);

			void	AddEffect(CMixerEffect *);

		private:
			TVector<CMixerEffect*> m_Effects;
		};
	}
}

#endif
