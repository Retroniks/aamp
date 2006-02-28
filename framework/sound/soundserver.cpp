// ----------------------------------------------------------------
// File: soundserver.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "soundserver.h"

using namespace NFramework;

CSoundServer* CSoundServer::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void CSoundServer::SetPostEffect(IMixerEffect *pEffect)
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
	m_PlayMode	= CSoundServer::EPlayMode_Normal;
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
CSoundServer::CVoiceLump* CSoundServer::AllocateVoices(int16 Num)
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
bool CSoundServer::ReleaseVoices(CVoiceLump *pVoiceLump)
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
void CSoundServer::AttachModule(IMusicModule *pModule)
{
	if (m_Started && pModule && pModule->IsReady())
	{
		m_pModule = pModule;
		m_pModule->Start();
	}
}

// ----------------------------------------------------------------
// Name:		TriggSound
// Description: None
// ----------------------------------------------------------------
CMixerVoice* CSoundServer::CVoiceLump::TriggSound(const CSound &Sound)
{
	int iChannel = Sound.m_Channel;

	if (iChannel == -1)
		iChannel = GetFreeChannel();

	m_Voices[iChannel].SetData(			Sound.m_pData[0], Sound.m_pData[1], Sound.m_DataLength);
	m_Voices[iChannel].SetPlayMode(		Sound.m_PlayMode);
	m_Voices[iChannel].SetLoopStart(	Sound.m_LoopStart);
	m_Voices[iChannel].SetLoopEnd(		Sound.m_LoopEnd);
	m_Voices[iChannel].SetFrequency(	Sound.m_Frequency);
	m_Voices[iChannel].SetVolume(		Sound.m_Volume);
	m_Voices[iChannel].SetPan(			Sound.m_Pan);
	m_Voices[iChannel].ResetPosition();

	return &m_Voices[iChannel];
}

// ----------------------------------------------------------------
// Name:		GetFreeChannel
// Description: None
// ----------------------------------------------------------------
int16 CSoundServer::CVoiceLump::GetFreeChannel()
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
int CSoundServer::GetNumVoices() const
{
	int n = 0;

	for (int i = 0; i < m_VoiceLumps.Length(); i++)
		for (int j = 0; j < m_VoiceLumps[i]->m_Voices.Length(); j++)
		if (m_VoiceLumps[i]->m_Voices[j].IsEnabled())
			n++;

	return n;
}
