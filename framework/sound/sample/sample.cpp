// ----------------------------------------------------------------
// File: sample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/sound/soundserver.h>
#include <framework/sound/softmixer/mixer.h>
#include "sample.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
ISample::ISample()
{
	m_pChannel = 0x0;
	m_SoundSource.m_Channel = -1;
	m_SoundSource.m_PlayMode = ISoundServer::EPlayMode_Normal;
}

// ----------------------------------------------------------------
// Name:		AlterPan
// Description: None
// ----------------------------------------------------------------
void ISample::AlterPan(int8 _Pan)
{
	m_pChannel->SetPan(_Pan);
}

// ----------------------------------------------------------------
// Name:		AlterVolume
// Description: None
// ----------------------------------------------------------------
void ISample::AlterVolume(uint8 _Volume)
{
	m_pChannel->SetVolume(_Volume);
}
