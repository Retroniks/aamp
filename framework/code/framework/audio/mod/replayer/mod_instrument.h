// ----------------------------------------------------------------
// File: mod_instrument.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod_waveform.h"
#include "mod_constants.h"

// ----------------------------------------------------------------
// Class:		FModuleSample
// Description:	N/A
// ----------------------------------------------------------------
class FModuleSample
{
public:
	FModuleSample();
	~FModuleSample();

	// Prepare sample after loaded
	void Prepare();

	FModuleWaveform m_Waveform;				// Waveform is created with the parameters below
	FModuleWaveform::LLoopMode m_LoopMode;	// Loop mode
	int32 m_nSamples;						// Number of PCM samples
	int32 m_LoopStart;						// Loop start sample position
	int32 m_LoopEnd;						// Loop end sample position
	int32 m_FineTune;						// Value depends on mod type
	uint8 m_Volume;							// 0 - 64
	uint8 m_Panning;						// 0 - 255
	sint8 m_RelativeNote;					// Relative note
	bool m_bValid;							// If everything was correct this will be true
};

// ----------------------------------------------------------------
// Class:		FModuleInstrument
// Description:	N/A
// ----------------------------------------------------------------
class FModuleInstrument
{
	friend class FModuleSong;

public:
	// Envelope flags
	enum
	{
		ENVELOPE_FLAG_ON		= F_BIT(0),
		ENVELOPE_FLAG_SUSTAIN	= F_BIT(1),
		ENVELOPE_FLAG_LOOP		= F_BIT(2),
	};

	// Envelope point
	struct LEnvelopePoint
	{
		uint16 x;							// Tick
		int16 y;							// Value as loaded
	};

	// Envelope parameters, sampled by the channel of each tracker
	struct LEnvelope
	{
		LEnvelope();

		LEnvelopePoint m_aPoints[F_MOD_MAX_ENVELOPE_POINTS];
		uint8 m_nPoints;
		uint8 m_iSustainPoint;
		uint8 m_iLoopStart;
		uint8 m_iLoopEnd;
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

	// Prepare instrument after loaded
	void Prepare();
	// Allocate n number of samples
	void AllocateSamples(int n);
	// Destroy all samples
	void DestroySamples();

	// Returns true if the specified index is a valid sample
	bool IsValidSample(int iSample) const;
	// Returns true if the specified index is a valid sample index
	bool IsValidSampleIndex(int iSample) const { return m_Samples.IsValidIndex(iSample); }
	// Returns true if this instrument have volume envelope enabled
	bool HasVolumeEnvelope() const { return m_VolumeEnvelope.m_Flags & ENVELOPE_FLAG_ON; }
	// Returns true if this instrument have panning envelope enabled
	bool HasPanningEnvelope() const { return m_PanningEnvelope.m_Flags & ENVELOPE_FLAG_ON; }

	// Returns the number of samples this instrument have
	int GetNumSamples() const { return m_Samples.GetNum(); }
	// Returns the sample index to use for the specified note number
	int GetSampleIndexForNote(int Note) const { F_ASSERT(Note >= 0 && Note < F_MOD_MAX_NOTES); return m_aNoteToSample[Note]; }
	// Returns a sample by index
	FModuleSample& GetSample(int i) { return m_Samples[i]; }
	// Returns a sample by index
	const FModuleSample& GetSample(int i) const { return m_Samples[i]; }

public:
	LEnvelope m_VolumeEnvelope;				// Volume envelope parameters
	LEnvelope m_PanningEnvelope;			// Panning envelope parameters
	LVibrato m_Vibrato;						// Vibrato parameters

	uint8 m_aNoteToSample[F_MOD_MAX_NOTES];	// Note number to sample index mapping table
	uint16 m_FadeOut;						// Fade-out volume
	bool m_bValid;							// If everything was correct this will be true

private:
	FArray<FModuleSample> m_Samples;		// Sample list
};
