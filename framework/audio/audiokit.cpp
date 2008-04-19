// ----------------------------------------------------------------
// File: audiokit.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/array.h>
#include <framework/base/fixedarray.h>
#include "mixer/mixereffect.h"
#include "audiokit.h"

namespace NFramework { namespace NAudioKit
{
	uint8					g_MixVolume;
	TFixedArray<int32>		g_MixBuffer;
	TArray<CMixerChunk*>	g_MixerChunks;
	CStreamFormat			g_StreamFormat;
	CMusicPlayer*			g_pMusicPlayer = 0x0;
#ifdef ENABLE_DSP_EFFECTS
	CMixerEffect*			g_pGlobalPostEffect = 0x0;
#endif
} }

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		AllocateVoices
// Description: None
// ----------------------------------------------------------------
NFramework::NAudioKit::CMixerChunk* NFramework::NAudioKit::AllocateVoices(int n)
{
	CMixerChunk *pChunk = new CMixerChunk(n);

	g_MixerChunks.InsertLast(pChunk);

	return pChunk;
}

// ----------------------------------------------------------------
// Name:		ReleaseVoices
// Description: None
// ----------------------------------------------------------------
bool NFramework::NAudioKit::ReleaseVoices(CMixerChunk *pMixerChunk)
{
	int i = g_MixerChunks.Find(pMixerChunk);

	if (i > -1)
	{
		SafeDelete(g_MixerChunks[i]);
		g_MixerChunks.EraseByIndex(i);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		AttachModule
// Description: None
// ----------------------------------------------------------------
void NFramework::NAudioKit::AttachModule(CMusicPlayer *pModule)
{
	if (pModule && pModule->IsReady())
		g_pMusicPlayer = pModule;
	else
		g_pMusicPlayer = 0x0;
}

// ----------------------------------------------------------------
// Name:		SetMixVolume
// Description: None
// ----------------------------------------------------------------
void NFramework::NAudioKit::SetMixVolume(int Bits)
{
	g_MixVolume = Bits;
}

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void NFramework::NAudioKit::SetPostEffect(CMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	g_pGlobalPostEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		HasPostEffect
// Description: None
// ----------------------------------------------------------------
bool NFramework::NAudioKit::HasPostEffect()
{
#ifdef ENABLE_DSP_EFFECTS
	return g_pGlobalPostEffect != 0x0;
#endif

	return false;
}

// ----------------------------------------------------------------
// Name:		GetFormat
// Description: None
// ----------------------------------------------------------------
const NFramework::NAudioKit::CStreamFormat& NFramework::NAudioKit::GetFormat()
{
	return g_StreamFormat;
}

// ----------------------------------------------------------------
// Name:		GetFramesFromTime
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::GetFramesFromTime(int ms)
{
	return g_StreamFormat.m_SampleRate * ms / 1000;
}

// ----------------------------------------------------------------
// Name:		GetFramesFromTime
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::GetFramesFromTime(fp32 ms)
{
	return int(g_StreamFormat.m_SampleRate * ms / 1000 + 0.5f);
}

// ----------------------------------------------------------------
// Name:		GetNumPlayingVoices
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::GetNumPlayingVoices()
{
	int n = 0;

	for (int i = 0; i < g_MixerChunks.GetLength(); i++)
		for (int j = 0; j < g_MixerChunks[i]->GetNumVoices(); j++)
			if (g_MixerChunks[i]->GetVoice(j).IsEnabled())
				n++;

	return n;
}
