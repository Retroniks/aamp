// ----------------------------------------------------------------
// File: voicegroup.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/staticstring.h>

class FMixer;
class FVoice;
class FSubmixVoice;

// ----------------------------------------------------------------
// Class:		FVoiceGroup
// Description: N/A
// ----------------------------------------------------------------
class FVoiceGroup
{
	F_DISALLOW_COPY_AND_ASSIGN(FVoiceGroup);

public:
	FVoiceGroup();
	~FVoiceGroup();

	// Create n voices
	void Create(const FStaticString& Name, FMixer& rMixer, FSubmixVoice& rSend, int nVoices);
	// Destroy
	void Destroy();

	// Returns the number of voices in this group
	int GetNumVoices() const { return m_Voices.GetNum(); }
	// Returns the number of playing voices in this group
	int GetNumPlayingVoices() const;
	// Return a voice by index
	FVoice& GetVoice(int i) { return *m_Voices[i]; }
	// Return a voice by index
	const FVoice& GetVoice(int i) const { return *m_Voices[i]; }
	// Returns a non-playing voice or nullptr if not found
	FVoice* FindFreeVoice();

private:
	FStaticString m_Name;
	FArrayPOD<FVoice*> m_Voices;
};
