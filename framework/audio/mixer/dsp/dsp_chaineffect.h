// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: dsp_chaineffect.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_AUDIO_CHAINEFFECT
#define FRAMEWORK_AUDIO_CHAINEFFECT

#include <framework/base/array.h>
#include <framework/audio/mixer/mixerdsp.h>

//
// Chain Effect
//
class CChainEffect : public FMixerDSP
{
public:
	void	Reset();
	void	Process(int32 Input, int32 &rOutput);
	void	Process(int32 InputL, int32 InputR, int32 &rOutputL, int32 &rOutputR);
	bool	IsDone(int Position, int Length);

	void	AddEffect(FMixerDSP *);

private:
	FArray<FMixerDSP*> m_Effects;
};

#endif
