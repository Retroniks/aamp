// ----------------------------------------------------------------
// File: voicegroup.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/staticstring.h>
#include <framework/audio/base/audioutil.h>
#include "submixvoice.h"

struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FVoiceGroupBase
// Description: N/A
// ----------------------------------------------------------------
class FVoiceGroupBase
{
public:
	virtual ~FVoiceGroupBase() { }
	virtual void Mix(const FAudioMixInfo&, fp32 OuterVolume) pure;

protected:
	FSubmixVoice* m_pSend = nullptr;
};

// ----------------------------------------------------------------
// Class:		FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
class FVoiceGroup : public FVoiceGroupBase
{
	F_DISALLOW_COPY_AND_ASSIGN(FVoiceGroup);

public:
	FVoiceGroup(const FAudioMixInfo& MixInfo, int nMaxVoices, FSubmixVoice& rSend);
	~FVoiceGroup();

	// Returns a non-playing voice or nullptr if not found
	T* FindFreeVoice();

	// Set volume in dB
	void SetVolumeDB(fp32 dB);

	// Returns the number of voices in this group
	int GetNumVoices() const { return m_Voices.GetNum(); }
	// Returns the number of playing voices in this group
	int GetNumPlayingVoices() const;
	// Return a voice by index
	T& GetVoice(int i) { return *m_Voices[i]; }
	// Return a voice by index
	const T& GetVoice(int i) const { return *m_Voices[i]; }

	// Mix voices
	virtual void Mix(const FAudioMixInfo&, fp32 OuterVolume) override;

protected:
	FArrayPOD<T*> m_Voices;
	FMutex m_Mutex;
	fp32 m_Volume = 1.0f;
};

// ----------------------------------------------------------------
// Function:	FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVoiceGroup<T>::FVoiceGroup(const FAudioMixInfo& MixInfo, int nMaxVoices, FSubmixVoice& rSend)
{
	m_pSend = &rSend;
	m_Voices.SetNum(nMaxVoices);

	for (int i = 0; i < nMaxVoices; i++)
	{
		m_Voices[i] = new T;
		m_Voices[i]->Reset(MixInfo);
	}
}

// ----------------------------------------------------------------
// Function:	~FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVoiceGroup<T>::~FVoiceGroup()
{
	if (m_pSend)
		m_pSend->Remove(this);

	for (auto pVoice : m_Voices)
		delete pVoice;

	m_Voices.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	FindFreeVoice
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
T* FVoiceGroup<T>::FindFreeVoice()
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	for (auto pVoice : m_Voices)
	{
		if (!pVoice->IsPlaying())
			return pVoice;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	SetVolumeDB
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::SetVolumeDB(fp32 dB)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	m_Volume = FAudioUtil::ConvertdB2Linear(dB);
}

// ----------------------------------------------------------------
// Function:	GetNumPlayingVoices
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
int FVoiceGroup<T>::GetNumPlayingVoices() const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	int n = 0;
	for (const auto pVoice : m_Voices)
	{
		if (pVoice->IsPlaying())
			++n;
	}
	return n;
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::Mix(const FAudioMixInfo& Context, fp32 OuterVolume)
{
	// TODO: This is ridiculous
	m_Mutex.Lock();
	const fp32 Volume = m_Volume * OuterVolume;
	m_Mutex.Unlock();

	for (auto pVoice : m_Voices)
		pVoice->Mix(Context, Volume);
}
