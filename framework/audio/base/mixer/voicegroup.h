// ----------------------------------------------------------------
// File: voicegroup.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/staticstring.h>

class FSubmixVoice;

// ----------------------------------------------------------------
// Class:		FVoiceGroupBase
// Description: N/A
// ----------------------------------------------------------------
class FVoiceGroupBase
{
public:
	virtual ~FVoiceGroupBase() { }
	virtual void Mix(const FAudioMixerContext&) pure;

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
	FVoiceGroup();
	~FVoiceGroup();

	// Create n voices
	void Create(const FStaticString& Name, int nMaxVoices, FSubmixVoice& rSend);
	// Destroy
	void Destroy();

	// Returns a non-playing voice or nullptr if not found
	T* FindFreeVoice();

	// Returns the number of voices in this group
	int GetNumVoices() const { return m_Voices.GetNum(); }
	// Returns the number of playing voices in this group
	int GetNumPlayingVoices() const;
	// Return a voice by index
	T& GetVoice(int i) { return *m_Voices[i]; }
	// Return a voice by index
	const T& GetVoice(int i) const { return *m_Voices[i]; }

	// Mix voices
	virtual void Mix(const FAudioMixerContext&) override;

protected:
	FStaticString m_Name;
	FArrayPOD<T*> m_Voices;
};

// ----------------------------------------------------------------
// Function:	FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVoiceGroup<T>::FVoiceGroup()
{
}

// ----------------------------------------------------------------
// Function:	~FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FVoiceGroup<T>::~FVoiceGroup()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::Create(const FStaticString& Name, int nMaxVoices, FSubmixVoice& rSend)
{
	Destroy();

	m_Name = Name;
	m_pSend = &rSend;
	m_Voices.SetNum(nMaxVoices);

	for (int i = 0; i < nMaxVoices; i++)
		m_Voices[i] = new T;

	m_pSend->Add(this);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::Destroy()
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
	for (auto pVoice : m_Voices)
	{
		if (!pVoice->IsPlaying())
			return pVoice;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetNumPlayingVoices
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
void FVoiceGroup<T>::Mix(const FAudioMixerContext& Context)
{
	for (auto pVoice : m_Voices)
		pVoice->Mix(Context);
}
