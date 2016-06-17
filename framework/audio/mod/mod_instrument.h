// ----------------------------------------------------------------
// File: mod_instrument.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include "mod_constants.h"

// ----------------------------------------------------------------
// Class:		FModuleSample
// Description: N/A
// ----------------------------------------------------------------
class FModuleSample
{
public:
	FModuleSample();
	~FModuleSample();

	void Prepare();
	bool AllocateData();

	bool m_bValid;
	int8 m_RelativeNote;
	int32 m_FineTune;		// Value depends on mod type
	uint8 m_Pan;			// 0 - 255
	uint8 m_Volume;			// 0 - 64
	uint8 m_PlayMode;		// Normal, Loop, Ping-Pong Loop
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	uint32 m_nSamples;
	int16* m_pData;
};

// ----------------------------------------------------------------
// Class:		FModuleInstrument
// Description: N/A
// ----------------------------------------------------------------
class FModuleInstrument
{
public:
	FModuleInstrument();
	~FModuleInstrument();

	void Prepare();
	void AllocateSamples(int n);
	void DestroySamples();

	FModuleSample& GetSampleRef(int i) { return m_pSamples[i]; }
	const FModuleSample& GetSampleRef(int i) const { return m_pSamples[i]; }
	const FModuleSample* GetSamplePtr(int i) const { return &m_pSamples[i]; }
	const FModuleSample* GetSampleForNote(int Note) const { return &m_pSamples[m_SampleTable[Note]]; }
	int GetSampleIndexForNote(int Note) const { return m_SampleTable[Note]; }
	int GetNumSamples() const { return m_nSamples; }
	bool IsValidSample(int i) const { return i >= 0 && i < m_nSamples; }
	bool HasVolumeEnvelope() const { return m_VolEnvelopeFlags & MOD_ENVELOPE_ON; }
	bool HasPanningEnvelope() const { return m_PanEnvelopeFlags & MOD_ENVELOPE_ON; }

public:
	bool m_bValid;
	uint8 m_SampleTable[96];

	// Volume envelope
	uint8 m_VolEnvelopeFlags;
	uint8* m_pVolEnvelopeTable;
	uint16 m_VolEnvelopeTableSize;
	uint16 m_VolSustainPoint;
	uint16 m_VolLoopStart;
	uint16 m_VolLoopEnd;

	// Panning envelope
	uint8 m_PanEnvelopeFlags;
	uint8* m_pPanEnvelopeTable;
	uint16 m_PanEnvelopeTableSize;
	uint16 m_PanSustainPoint;
	uint16 m_PanLoopStart;
	uint16 m_PanLoopEnd;

	// Fade Out
	uint16 m_FadeOut;

	// Vibrato
	uint8 m_VibType;
	uint8 m_VibSweep;
	uint8 m_VibDepth;
	uint8 m_VibRate;

private:
	uint8 m_nSamples;
	FModuleSample* m_pSamples;
};
