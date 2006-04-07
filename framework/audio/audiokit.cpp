// ----------------------------------------------------------------
// File: audiokit.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#define MACRO_CALL_MEMBER(Object, Func)  ((Object).*(Object.Func))

#include <foo/base/memory.h>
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
void CAudioKit::AttachModule(CMusicModule *pModule)
{
	if (m_Started && pModule && pModule->IsReady())
	{
		m_pModule = pModule;
		m_pModule->Start();
	}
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

// ----------------------------------------------------------------
// Name:		MixerCallback
// Description: None
// ----------------------------------------------------------------
void CAudioKit::MixerCallback(int16 *pOutput, uint32 Samples)
{
	static int32 TimeCounter;

	// Module player
	if (m_pModule && m_pModule->IsPlaying())
	{
		// Some Sample Rate -> BPM Conversion
		TimeCounter += Samples * m_pModule->GetBPM() << 1;

		if (TimeCounter >= m_Format.m_SampleRate * 5)
		{
			TimeCounter -= m_Format.m_SampleRate * 5;
			m_pModule->Player();
		}
	}

	int32 *pMixBuffer = m_MixBuffer.GetPointer();

	// Make silence
	NFoo::MemorySet(pMixBuffer, 0, sizeof(*pMixBuffer) * m_Format.m_BufferSize);

	// Mix voices
	for (int i = 0; i < m_MixerChunks.GetLength(); i++)
		MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, m_Format.m_BufferSize, m_MixerChunks[i]->GetVoices(), m_MixerChunks[i]->GetNumVoices());

	// Fill output buffer
#ifdef ENABLE_DSP_EFFECTS
	if (m_pEffect)
	{
		if (m_Format.m_FormatChannels == 1)
		{
			for (int i = 0; i < m_Format.m_BufferSize; i++)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixVolume, -0x8000, 0x7FFF));
			}
		}
		else
		{
			for (int i = 0; i < m_Format.m_BufferSize; i += 2)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixVolume, -0x8000, 0x7FFF));
				*pOutput++ = int16(Clamp(pMixBuffer[i+1] >> m_MixVolume, -0x8000, 0x7FFF));
			}
		}
	}
	else
		for (int i = 0; i < m_Format.m_BufferSize; i++)
			*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixVolume, -0x8000, 0x7FFF));
#else
	for (int i = 0; i < m_Format.m_BufferSize; i++)
		*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixVolume, -0x8000, 0x7FFF));
#endif
}
