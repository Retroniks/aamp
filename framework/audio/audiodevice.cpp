// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: audiodevice.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/array.h>
#include <framework/base/fixedarray.h>
#include "mixer/mixerdsp.h"
#include "mixer/mixer.h"
#include "audiodevice.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateMixerBoard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NAudioKit::CMixerBoard* NAudioKit::CAudioDevice::CreateMixerBoard(int Channels)
{
	CMixerBoard *pMixer = new CMixerBoard(Channels);

	m_Mixers.PushBack(pMixer);

	return pMixer;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DestroyMixerBoard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NAudioKit::CAudioDevice::DestroyMixerBoard(CMixerBoard *pMixer)
{
	int i = m_Mixers.Find(pMixer);

	if (i > -1)
	{
		FW_SAFEDELETE(m_Mixers[i]);
		m_Mixers.RemoveAt(i);

		return true;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetMusicCallback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NAudioKit::CAudioDevice::SetMusicCallback(NAudioKit::CMusicCallback *pCallback)
{
	if (pCallback)
		m_pMusicCallback = pCallback;
	else
		m_pMusicCallback = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFramesFromTime
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NAudioKit::CAudioDevice::GetFramesFromTime(int ms) const
{
	return m_SampleRate * ms / 1000;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFramesFromTime
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NAudioKit::CAudioDevice::GetFramesFromTime(fp32 ms) const
{
	return int(m_SampleRate * ms / 1000 + 0.5f);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetNumberOfChannels
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NFramework::NAudioKit::CAudioDevice::GetNumberOfChannels() const
{
	return (int)m_Format;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetNumberOfPlayingVoices
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int32 NAudioKit::CAudioDevice::GetNumberOfPlayingVoices() const
{
	int n = 0;

	for (int i = 0; i < m_Mixers.GetSize(); i++)
	{
		for (int j = 0; j < m_Mixers[i]->GetNumberOfVoices(); j++)
			if (m_Mixers[i]->GetVoice(j).IsEnabled())
				n++;
	}

	return n;
}
