// ----------------------------------------------------------------
// File: voicegroup.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "submixvoice.h"
#include "voicegroup.h"
#include "voice.h"
#include "mixer.h"

// ----------------------------------------------------------------
// Function:	FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
FVoiceGroup::FVoiceGroup()
{
}

// ----------------------------------------------------------------
// Function:	~FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
FVoiceGroup::~FVoiceGroup()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FVoiceGroup::Create(const FStaticString& Name, FMixer& rMixer, FSubmixVoice& rSend, int nVoices)
{
	Destroy();

	m_Name = Name;
	m_Voices.SetNum(nVoices);

	for (int i = 0; i < nVoices; i++)
		m_Voices[i] = rMixer.CreateVoice(rSend);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FVoiceGroup::Destroy()
{
	for (FVoice* pVoice : m_Voices)
		delete pVoice;

	m_Voices.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	GetNumPlayingVoices
// Description: N/A
// ----------------------------------------------------------------
int FVoiceGroup::GetNumPlayingVoices() const
{
	int n = 0;

	for (const FVoice* pVoice : m_Voices)
	{
		if (pVoice->IsPlaying())
			++n;
	}

	return n;
}

// ----------------------------------------------------------------
// Function:	FindFreeVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice* FVoiceGroup::FindFreeVoice()
{
	for (FVoice* pVoice : m_Voices)
	{
		if (!pVoice->IsPlaying())
			return pVoice;
	}

	return nullptr;
}
