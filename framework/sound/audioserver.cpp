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
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSound::CSound()
{
	m_PlayMode	= CAudioServer::EPlayMode_Normal;
	m_LoopStart = 0;
	m_LoopEnd	= 0;
	m_Channel	= -1;
	m_Volume	= 128;
	m_Pan		= 0;

	m_pData[0]	= 0x0;
	m_pData[1]	= 0x0;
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
void CAudioServer::AttachModule(IMusicModule *pModule)
{
	if (m_Started && pModule && pModule->IsReady())
	{
		m_pModule = pModule;
		m_pModule->Start();
	}
}

// ----------------------------------------------------------------
// Name:		QuickTriggSound
// Description: None
// ----------------------------------------------------------------
CMixerVoice* CAudioServer::CVoiceLump::QuickTriggSound(const CSound &Sound)
{
	int iChannel = Sound.m_Channel;

	if (iChannel == -1)
		iChannel = GetFreeChannel();

	m_Voices[iChannel].SetData(			Sound.m_pData[0], Sound.m_pData[1], Sound.m_DataLength);
	m_Voices[iChannel].SetPlayMode(		Sound.m_PlayMode);
	m_Voices[iChannel].SetLoopStart(	Sound.m_LoopStart);
	m_Voices[iChannel].SetLoopEnd(		Sound.m_LoopEnd);
	m_Voices[iChannel].SetSampleRate(	Sound.m_SampleRate);
	m_Voices[iChannel].SetVolume(		Sound.m_Volume);
	m_Voices[iChannel].SetPan(			Sound.m_Pan);
	m_Voices[iChannel].ResetPosition();

	return &m_Voices[iChannel];
}

// ----------------------------------------------------------------
// Name:		GetFreeChannel
// Description: None
// ----------------------------------------------------------------
int16 CAudioServer::CVoiceLump::GetFreeChannel()
{
	for (int i = 0; i < m_Voices.Length(); i++)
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

	for (int i = 0; i < m_VoiceLumps.Length(); i++)
		for (int j = 0; j < m_VoiceLumps[i]->m_Voices.Length(); j++)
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

	int32 *pMixBuffer = m_MixBuffer.LinearAddress();

	// Make silence
	NFoo::MemorySet(pMixBuffer, 0, sizeof(*pMixBuffer) * m_SoundFormat.m_BufferSize);

	// Mix channels
	for (int i = 0; i < m_VoiceLumps.Length(); i++)
		MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, m_SoundFormat.m_BufferSize, m_VoiceLumps[i]->m_Voices.LinearAddress(), m_VoiceLumps[i]->m_Voices.Length());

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
