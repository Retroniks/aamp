// ----------------------------------------------------------------
// File: audiokit.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "mixer/mixereffect.h"
#include "audiokit.h"

namespace NFramework { namespace NAudioKit
{
	uint8					m_MixVolume;
	TStaticVector<int32>	m_MixBuffer;
	TVector<CMixerChunk*>	m_MixerChunks;
	CStreamFormat			m_StreamFormat;
	CMusicPlayer*			m_pModule;
#ifdef ENABLE_DSP_EFFECTS
	CMixerEffect*			m_pEffect;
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

	m_MixerChunks.InsertLast(pChunk);

	return pChunk;
}

// ----------------------------------------------------------------
// Name:		ReleaseVoices
// Description: None
// ----------------------------------------------------------------
bool NFramework::NAudioKit::ReleaseVoices(CMixerChunk *pMixerChunk)
{
	int i = m_MixerChunks.Find(pMixerChunk);

	if (i > -1)
	{
		SafeDelete(m_MixerChunks[i]);
		m_MixerChunks.EraseByIndex(i);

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
		m_pModule = pModule;
	else
		m_pModule = 0x0;
}

// ----------------------------------------------------------------
// Name:		SetMixVolume
// Description: None
// ----------------------------------------------------------------
void NFramework::NAudioKit::SetMixVolume(int Bits)
{
	m_MixVolume = Bits;
}

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void NFramework::NAudioKit::SetPostEffect(CMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		HasPostEffect
// Description: None
// ----------------------------------------------------------------
bool NFramework::NAudioKit::HasPostEffect()
{
#ifdef ENABLE_DSP_EFFECTS
	return m_pEffect != 0x0;
#endif

	return false;
}

// ----------------------------------------------------------------
// Name:		GetFormat
// Description: None
// ----------------------------------------------------------------
const NFramework::NAudioKit::CStreamFormat& NFramework::NAudioKit::GetFormat()
{
	return m_StreamFormat;
}

// ----------------------------------------------------------------
// Name:		GetFramesFromTime
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::GetFramesFromTime(int ms)
{
	return m_StreamFormat.m_SampleRate * ms / 1000;
}

// ----------------------------------------------------------------
// Name:		GetNumVoices
// Description: None
// ----------------------------------------------------------------
int NFramework::NAudioKit::GetNumVoices()
{
	int n = 0;

	for (int i = 0; i < m_MixerChunks.GetLength(); i++)
		for (int j = 0; j < m_MixerChunks[i]->GetNumVoices(); j++)
			if (m_MixerChunks[i]->GetVoice(j).IsEnabled())
				n++;

	return n;
}
