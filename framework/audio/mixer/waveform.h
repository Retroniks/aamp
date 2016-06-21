// ----------------------------------------------------------------
// File: waveform.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FWaveform
// Description: N/A
// ----------------------------------------------------------------
class FWaveform
{
public:
	enum LPlayMode
	{
		PLAYMODE_ONE_SHOT,
		PLAYMODE_LOOP_FORWARD,
		PLAYMODE_LOOP_PINGPONG
	};

	FWaveform();
	~FWaveform();

	// Allocate from signed 8 bit PCM
	void Allocate(const int8* pPCM, uint nSamples);
	// Allocate from signed 16 bit PCM
	void Allocate(const int16* pPCM, uint nSamples);
	// Create must be called after Allocate
	void Create(LPlayMode, uint LoopStart, uint LoopEnd);
	// Free memory
	void Destroy();

	// Returns pointer to PCM data
	const int16* GetPCM() const { return m_pPCM; }
	// Returns the play-mode
	LPlayMode GetPlayMode() const { return m_PlayMode; }
	// Returns the number of samples
	uint GetNumSamples() const { return m_nSamples; }
	// Returns the loop start sample position
	uint GetLoopStart() const { return m_LoopStart; }
	// Returns the loop end sample position
	uint GetLoopEnd() const { return m_LoopEnd; }

private:
	int16* m_pPCM;
	uint32 m_nSamples;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	LPlayMode m_PlayMode;
};
