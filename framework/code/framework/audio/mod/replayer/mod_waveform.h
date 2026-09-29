// ----------------------------------------------------------------
// File: mod_waveform.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

// ----------------------------------------------------------------
// Class:		FModuleWaveform
// Description:	N/A
// ----------------------------------------------------------------
class FModuleWaveform
{
public:
	enum LLoopMode
	{
		LOOP_NONE,
		LOOP_FORWARD,
		LOOP_BIDIRECTIONAL
	};

	FModuleWaveform();
	~FModuleWaveform();

	// Allocate from signed 8 bit PCM
	void Allocate(const int8* pPCM, uint nSamples);
	// Allocate from signed 16 bit PCM
	void Allocate(const int16* pPCM, uint nSamples);
	// Create must be called after Allocate
	void Create(LLoopMode, uint LoopStart, uint LoopEnd, LLoopMode SustainLoopMode = LOOP_NONE, uint SustainLoopStart = 0, uint SustainLoopEnd = 0);
	// Free memory
	void Destroy();

	// Returns pointer to PCM data
	const int16* GetPCM() const { return m_pPCM; }
	// Returns the loop mode
	LLoopMode GetLoopMode() const { return m_LoopMode; }
	// Returns the number of samples
	uint GetNumSamples() const { return m_nSamples; }
	// Returns the loop start sample position
	uint GetLoopStart() const { return m_LoopStart; }
	// Returns the loop end sample position
	uint GetLoopEnd() const { return m_LoopEnd; }
	// Returns the sustain loop mode, which a voice plays until it is released
	LLoopMode GetSustainLoopMode() const { return m_SustainLoopMode; }
	// Returns the sustain loop start sample position
	uint GetSustainLoopStart() const { return m_SustainLoopStart; }
	// Returns the sustain loop end sample position
	uint GetSustainLoopEnd() const { return m_SustainLoopEnd; }

private:
	int16* m_pPCM;
	uint32 m_nSamples;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	uint32 m_SustainLoopStart;
	uint32 m_SustainLoopEnd;
	LLoopMode m_LoopMode;
	LLoopMode m_SustainLoopMode;
};
