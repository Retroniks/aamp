// ----------------------------------------------------------------
// File: soundserver.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "soundserver.h"

using namespace NFramework;

ISoundServer* ISoundServer::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void ISoundServer::SetPostEffect(IMixerEffect *pEffect)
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
	m_PlayMode	= ISoundServer::EPlayMode_Normal;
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
CSoundServer::CVoiceLump* CSoundServer_PortAudio::AllocateVoices(int16 Num)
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
