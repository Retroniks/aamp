// ----------------------------------------------------------------
// File: audiokit.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "mixer/mixereffect.h"
#include "audiokit.h"

using namespace NFramework;

CAudioKit* CAudioKit::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void CAudioKit::SetPostEffect(CMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		HasPostEffect
// Description: None
// ----------------------------------------------------------------
bool CAudioKit::HasPostEffect() const
{
#ifdef ENABLE_DSP_EFFECTS
	return m_pEffect != 0x0;
#endif

	return false;
}

// ----------------------------------------------------------------
// Name:		AllocateVoices
// Description: None
// ----------------------------------------------------------------
CMixerChunk* CAudioKit::AllocateVoices(int n)
{
	CMixerChunk *pChunk = new CMixerChunk(n);

	m_MixerChunks.InsertLast(pChunk);

	return pChunk;
}

// ----------------------------------------------------------------
// Name:		ReleaseVoices
// Description: None
// ----------------------------------------------------------------
bool CAudioKit::ReleaseVoices(CMixerChunk *pMixerChunk)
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
void CAudioKit::AttachModule(CMusicPlayer *pModule)
{
	if (m_Started && pModule && pModule->IsReady())
		m_pModule = pModule;
	else
		m_pModule = 0x0;
}

// ----------------------------------------------------------------
// Name:		GetNumVoices
// Description: None
// ----------------------------------------------------------------
int CAudioKit::GetNumVoices() const
{
	int n = 0;

	for (int i = 0; i < m_MixerChunks.GetLength(); i++)
		for (int j = 0; j < m_MixerChunks[i]->GetNumVoices(); j++)
		if (m_MixerChunks[i]->GetVoice(j).IsEnabled())
			n++;

	return n;
}
