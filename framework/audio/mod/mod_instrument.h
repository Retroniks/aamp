// ----------------------------------------------------------------
// File: mod_instrument.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mixer/waveform.h>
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

	FWaveform m_Waveform;
	uint32 m_nSamples;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	sint32 m_FineTune;		// Value depends on mod type
	uint8 m_Volume;			// 0 - 64
	uint8 m_Panning;		// 0 - 255
	uint8 m_PlayMode;		// Normal, Loop, Ping-Pong Loop
	sint8 m_RelativeNote;
	bool m_bValid;
};

// ----------------------------------------------------------------
// Class:		FModuleInstrument
// Description: N/A
// ----------------------------------------------------------------
class FModuleInstrument
{
public:
	struct LVibrato
	{
		LVibrato();

		uint8 m_Type;
		uint8 m_Sweep;
		uint8 m_Depth;
		uint8 m_Rate;
	};

	struct LEnvelope
	{
		LEnvelope();

		uint8* m_pTable;
		uint16 m_TableSize;
		uint16 m_SustainPoint;
		uint16 m_LoopStart;
		uint16 m_LoopEnd;
		uint8 m_Flags;
	};

	FModuleInstrument();
	~FModuleInstrument();

	void Prepare();
	void AllocateSamples(int n);
	void DestroySamples();

	bool IsValidSample(int i) const { return i >= 0 && i < m_nSamples; }
	bool HasVolumeEnvelope() const { return m_VolumeEnvelope.m_Flags & MOD_ENVELOPE_ON; }
	bool HasPanningEnvelope() const { return m_PanningEnvelope.m_Flags & MOD_ENVELOPE_ON; }

	int GetNumSamples() const { return m_nSamples; }
	int GetSampleIndexForNote(int Note) const { return m_SampleTable[Note]; }
	FModuleSample* GetSample(int i) { return &m_pSamples[i]; }
	const FModuleSample* GetSample(int i) const { return &m_pSamples[i]; }
	const FModuleSample* GetSampleForNote(int Note) const { return &m_pSamples[m_SampleTable[Note]]; }

public:
	bool m_bValid;
	uint8 m_SampleTable[96];
	uint16 m_FadeOut;

	LVibrato m_Vibrato;
	LEnvelope m_VolumeEnvelope;
	LEnvelope m_PanningEnvelope;

private:
	uint8 m_nSamples;
	FModuleSample* m_pSamples;
};
