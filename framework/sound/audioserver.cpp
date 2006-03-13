// ----------------------------------------------------------------
// File: audioserver.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#define MACRO_CALL_MEMBER(Object, Func)  ((Object).*(Object.Func))

#include <foo/base/memory.h>
#include "audioserver.h"

using namespace NFramework;

CAudioServer* CAudioServer::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void CAudioServer::SetPostEffect(IMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}

// ----------------------------------------------------------------
// Name:		AllocateVoices
// Description: None
// ----------------------------------------------------------------
CAudioServer::CVoiceLump* CAudioServer::AllocateVoices(int16 Num)
{
	CVoiceLump *pVoices = new CVoiceLump;
	pVoices->m_Voices.SetLength(Num);

	m_VoiceLumps.InsertLast(pVoices);

	return pVoices;
}

// ----------------------------------------------------------------
// Name:		ReleaseVoices
// Description: None
// ----------------------------------------------------------------
bool CAudioServer::ReleaseVoices(CVoiceLump *pVoiceLump)
{
	int i = m_VoiceLumps.Find(pVoiceLump);

	if (i > -1)
	{
		SafeDelete(m_VoiceLumps[i]);
		m_VoiceLumps.EraseByIndex(i);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		AttachModule
// Description: None
// ----------------------------------------------------------------
void CAudioServer::AttachModule(CMusicModule *pModule)
{
	if (m_Started && pModule && pModule->IsReady())
	{
		m_pModule = pModule;
		m_pModule->Start();
	}
}

// ----------------------------------------------------------------
// Name:		GetFreeChannel
// Description: None
// ----------------------------------------------------------------
int16 CAudioServer::CVoiceLump::GetFreeChannel()
{
	for (int i = 0; i < m_Voices.GetLength(); i++)
		if (!m_Voices[i].IsEnabled())
			return i;

	return 0;
}

// ----------------------------------------------------------------
// Name:		GetNumVoices
// Description: None
// ----------------------------------------------------------------
int CAudioServer::GetNumVoices() const
{
	int n = 0;

	for (int i = 0; i < m_VoiceLumps.GetLength(); i++)
		for (int j = 0; j < m_VoiceLumps[i]->m_Voices.GetLength(); j++)
		if (m_VoiceLumps[i]->m_Voices[j].IsEnabled())
			n++;

	return n;
}

// ----------------------------------------------------------------
// Name:		MixerCallback
// Description: None
// ----------------------------------------------------------------
void CAudioServer::MixerCallback(int16 *pOutput, uint32 Samples)
{
	static int32 TimeCounter;

	// Module player
	if (m_pModule && m_pModule->IsPlaying())
	{
		// Some Sample Rate -> BPM Conversion
		TimeCounter += Samples * m_pModule->GetBPM() << 1;

		if (TimeCounter >= m_SoundFormat.m_SampleRate * 5)
		{
			TimeCounter -= m_SoundFormat.m_SampleRate * 5;
			m_pModule->Player();
		}
	}

	int32 *pMixBuffer = m_MixBuffer.GetPointer();

	// Make silence
	NFoo::MemorySet(pMixBuffer, 0, sizeof(*pMixBuffer) * m_SoundFormat.m_BufferSize);

	// Mix channels
	for (int i = 0; i < m_VoiceLumps.GetLength(); i++)
		MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, m_SoundFormat.m_BufferSize, m_VoiceLumps[i]->m_Voices.GetPointer(), m_VoiceLumps[i]->m_Voices.GetLength());

	// Fill output buffer
#ifdef ENABLE_DSP_EFFECTS
	if (m_pEffect)
	{
		if (m_SoundFormat.m_FormatChannels == 1)
		{
			for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixerVolume, -0x8000, 0x7FFF));
			}
		}
		else
		{
			for (int i = 0; i < m_SoundFormat.m_BufferSize; i += 2)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixerVolume, -0x8000, 0x7FFF));
				*pOutput++ = int16(Clamp(pMixBuffer[i+1] >> m_MixerVolume, -0x8000, 0x7FFF));
			}
		}
	}
	else
		for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
			*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixerVolume, -0x8000, 0x7FFF));
#else
	for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
		*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixerVolume, -0x8000, 0x7FFF));
#endif
}
