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

	// Prepare sample after loaded
	void Prepare();

	FWaveform m_Waveform;
	FWaveform::LPlayMode m_PlayMode;
	uint32 m_nSamples;
	uint32 m_LoopStart;
	uint32 m_LoopEnd;
	sint32 m_FineTune;		// Value depends on mod type
	uint8 m_Volume;			// 0 - 64
	uint8 m_Panning;		// 0 - 255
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
	// Envelope flags
	enum
	{
		ENVELOPE_FLAG_ON		= F_BIT(0),
		ENVELOPE_FLAG_SUSTAIN	= F_BIT(1),
		ENVELOPE_FLAG_LOOP		= F_BIT(2),
	};

	// Envelope parameters
	struct LEnvelope
	{
		LEnvelope();
		~LEnvelope();

		uint8* m_pTable;
		uint16 m_TableSize;
		uint16 m_SustainPoint;
		uint16 m_LoopStart;
		uint16 m_LoopEnd;
		uint8 m_Flags;
	};

	// Vibrato parameters
	struct LVibrato
	{
		LVibrato();

		uint8 m_Type;
		uint8 m_Sweep;
		uint8 m_Depth;
		uint8 m_Rate;
	};

	FModuleInstrument();
	~FModuleInstrument();

	void Prepare();
	void AllocateSamples(int n);
	void DestroySamples();

	bool IsValidSample(int i) const { return m_Samples.IsValidIndex(i); }
	bool HasVolumeEnvelope() const { return m_VolumeEnvelope.m_Flags & ENVELOPE_FLAG_ON; }
	bool HasPanningEnvelope() const { return m_PanningEnvelope.m_Flags & ENVELOPE_FLAG_ON; }

	int GetNumSamples() const { return m_Samples.GetNum(); }
	int GetSampleIndexForNote(int Note) const { return m_SampleTable[Note]; }
	FModuleSample* GetSample(int i) { return &m_Samples[i]; }
	const FModuleSample* GetSample(int i) const { return &m_Samples[i]; }
	const FModuleSample* GetSampleForNote(int Note) const { return &m_Samples[m_SampleTable[Note]]; }
	
	const LEnvelope& GetVolumeEnvelope() const { return m_VolumeEnvelope; }
	const LEnvelope& GetPanningEnvelope() const { return m_PanningEnvelope; }
	const LVibrato& GetVibrato() const { return m_Vibrato; }

//private:
	LEnvelope m_VolumeEnvelope;
	LEnvelope m_PanningEnvelope;
	LVibrato m_Vibrato;

	uint8 m_SampleTable[96];
	uint16 m_FadeOut;
	bool m_bValid;

private:
	FArray<FModuleSample> m_Samples;
};
