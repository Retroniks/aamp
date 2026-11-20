// ----------------------------------------------------------------
// File: voicegroup.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <atomic>
#include <framework/base/container/array.h>
#include <framework/audio/base/audioutil.h>
#include "submixvoice.h"

struct FAudioMixInfo;

// ----------------------------------------------------------------
// Class:		FVoiceGroupBase
// Description:	N/A
// ----------------------------------------------------------------
class FVoiceGroupBase
{
public:
	virtual ~FVoiceGroupBase() { }
	virtual void Mix(const FAudioMixInfo&) pure;

protected:
	FSubmixVoice* m_pSend = nullptr;
};

// ----------------------------------------------------------------
// Class:		FVoiceGroup
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
class FVoiceGroup : public FVoiceGroupBase
{
	F_DELETE_COPY_MOVE_ASSIGN(FVoiceGroup);

public:
	template <typename... TArgs> FVoiceGroup(const FAudioMixInfo& MixInfo, int nMaxVoices, FSubmixVoice& rSend, TArgs&&... Args);
	~FVoiceGroup();

	// Returns a non-playing voice or nullptr if not found
	T* FindFreeVoice();

	// Set volume in dB (thread-safe)
	void SetVolumeDB(float32 dB);

	// Returns the number of voices in this group
	int GetNumVoices() const { return m_Voices.GetNum(); }
	// Returns the number of playing voices in this group
	int GetNumPlayingVoices() const;
	// Return a voice by index
	T& GetVoice(int i) { return *m_Voices[i]; }
	// Return a voice by index
	const T& GetVoice(int i) const { return *m_Voices[i]; }

	// Mix voices
	virtual void Mix(const FAudioMixInfo&) override;

protected:
	FArray<T*> m_Voices;
	std::atomic<float32> m_Volume = 1.0f;
};

// ----------------------------------------------------------------
// Function:	FVoiceGroup
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
template <typename... TArgs>
FVoiceGroup<T>::FVoiceGroup(const FAudioMixInfo& MixInfo, int nMaxVoices, FSubmixVoice& rSend, TArgs&&... Args)
{
	m_pSend = &rSend;
	m_Voices.SetNum(nMaxVoices);

	for (int i = 0; i < nMaxVoices; i++)
	{
		m_Voices[i] = new T(Args...);
		m_Voices[i]->Reset(MixInfo);
	}
}

// ----------------------------------------------------------------
// Function:	~FVoiceGroup
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
T* FVoiceGroup<T>::FindFreeVoice()
{
	for (auto pVoice : m_Voices)
	{
		if (!pVoice->IsPlaying())
			return pVoice;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	SetVolumeDB
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::SetVolumeDB(float32 dB)
{
	m_Volume.store(FAudioUtil::ConvertdB2Linear(dB), std::memory_order_relaxed);
}

// ----------------------------------------------------------------
// Function:	GetNumPlayingVoices
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
int FVoiceGroup<T>::GetNumPlayingVoices() const
{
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
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::Mix(const FAudioMixInfo& Context)
{
	const float32 Volume = m_Volume.load(std::memory_order_relaxed);

	for (auto pVoice : m_Voices)
		pVoice->Mix(Context, Volume);
}
