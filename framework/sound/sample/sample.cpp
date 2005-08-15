// ----------------------------------------------------------------
// File: sample.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/sound/soundserver.h>
#include <framework/sound/softmixer/mixer.h>
#include "sample.h"

using namespace NFramework;

namespace
{
}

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
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void ISample::SetPan(int8 _Pan)
{
	m_pChannel->SetPan(_Pan);
}
