// ----------------------------------------------------------------
// File: chaineffect.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_CHAINEFFECT
#define FRAMEWORK_CHAINEFFECT

#include <framework/func/vector.h>
#include "../mixereffect.h"

namespace NFramework
{	
	//
	// Chain Effect
	//
	class CChainEffect : public IMixerEffect
	{
	public:
		CChainEffect();
		~CChainEffect();

		void	Reset();
		void	Process(int32 Input, int32 &rOutput);
		void	Process(int32 LInput, int32 RInput, int32 &rLOutput, int32 &rROutput);
		bool	IsDone(int Position, int Length);

		void	AddEffect(IMixerEffect *);

	private:
		TVector<IMixerEffect*> m_Effects;
	};
}

#endif
