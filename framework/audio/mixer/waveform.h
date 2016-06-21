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
	FWaveform();
	~FWaveform();

	// Create from signed 8 bit PCM
	void Create(const int8* pPCM, int nSamples);
	// Create from signed 16 bit PCM
	void Create(const int16* pPCM, int nSamples);
	// Free memory
	void Destroy();

	// Prepare sample for forward looping
	void PrepareForwardLoop(uint LoopStart, uint LoopEnd);
	// Prepare sample for ping-pong looping
	void PreparePingPongLoop(uint LoopStart, uint LoopEnd);

	// Returns pointer to PCM data
	const int16* GetPCM() const { return m_pPCM; }
	// Returns the number of samples
	uint GetNumSamples() const { return m_nSamples; }

private:
	int16* m_pPCM;
	int m_nSamples;
};
